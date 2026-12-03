#!/usr/bin/env bash
# mayhem/build.sh — build panda3d's fuzz harnesses (sanitized) and the oracle tools (normal flags).
# Runs inside the commit image as `mayhem` in /mayhem; re-runnable and offline (no fetches:
# panda3d's CMake build uses only apt packages already in the image and prebuilt parser sources).
set -euo pipefail
[ -n "${SOURCE_DATE_EPOCH:-}" ] || unset SOURCE_DATE_EPOCH

: "${SANITIZER_FLAGS=-fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer}"
: "${DEBUG_FLAGS:=-g -gdwarf-3}"
: "${CC:=clang}" ; : "${CXX:=clang++}" ; : "${LIB_FUZZING_ENGINE:=-fsanitize=fuzzer}"
: "${MAYHEM_JOBS:=$(nproc)}"
: "${COVERAGE_FLAGS=}"
: "${STANDALONE_FUZZ_MAIN:=/opt/mayhem/StandaloneFuzzTargetMain.c}"
export SANITIZER_FLAGS DEBUG_FLAGS CC CXX LIB_FUZZING_ENGINE MAYHEM_JOBS COVERAGE_FLAGS

cd "$SRC"

# Dependency-free static build: no Python, no audio/display backends; zlib from apt.
CMAKE_OPTS=(
  -G Ninja
  -DCMAKE_BUILD_TYPE=Standard
  -DBUILD_SHARED_LIBS=OFF
  -DHAVE_PYTHON=OFF
  -DBUILD_DIRECT=ON
  -DBUILD_CONTRIB=OFF
  -DBUILD_MODELS=OFF
  -DBUILD_TESTS=OFF
  -DHAVE_AUDIO=OFF
  -DHAVE_OPENSSL=OFF
)

# 1) Sanitized + SanCov-instrumented library build (fuzz targets).
FB="$SRC/mayhem/build-fuzz"
# Three UBSan checks are relaxed (only these; ASan and the rest of UBSan stay on and halting),
# because each fires on EVERY input of a target, so the target could never get past it:
#  alignment       — panda3d's class allocator (MemoryHook / DeletedChain operator new) hands out
#                    16-byte-aligned blocks for over-aligned classes such as MainThread; UBSan
#                    reports it in Thread::init_main_thread() at startup, before any input is read.
#  bool            — BamReader's constructor leaves _file_stdfloat_double uninitialized and init()
#                    reads it (get_datagram -> set_stdfloat_double) before parsing the header, so
#                    every .bam load trips "invalid value for type bool".
#  pointer-overflow — PNMReader::read_data computes `alpha + y * _x_size` with alpha == nullptr for
#                    every image without an alpha channel.
#  function        — FactoryBase::make_instance calls every bam make_from_bam() creator through a
#                    generic TypedObject *(*)(const FactoryParams &) pointer, on every .bam load.
UBSAN_RELAX="-fno-sanitize=alignment,bool,pointer-overflow,function"
FUZZ_CFLAGS="$SANITIZER_FLAGS $UBSAN_RELAX -fsanitize=fuzzer-no-link $DEBUG_FLAGS"
cmake -S "$SRC" -B "$FB" "${CMAKE_OPTS[@]}" \
  -DCMAKE_C_FLAGS="$FUZZ_CFLAGS" -DCMAKE_CXX_FLAGS="$FUZZ_CFLAGS"
cmake --build "$FB" -j"$MAYHEM_JOBS"
# Panda3D headers live in their source dirs (plus generated ones in the build tree); the install
# step does not ship all of them. dtool/src/parser-inc holds fake headers for interrogate: skip it.
INCS=(-I"$FB/include" -I"$SRC/mayhem/harnesses")
while IFS= read -r d; do INCS+=(-I"$d"); done < <(
  find "$SRC/dtool/src" "$SRC/panda/src" "$SRC/direct/src" "$SRC/pandatool/src" \
    -mindepth 1 -maxdepth 1 -type d ! -name parser-inc | sort
  find "$FB/cmake" -name '*.h' -exec dirname {} \; | sort -u)
LIBS=(-Wl,--start-group "$FB"/lib/*.a -Wl,--end-group -lz -ldl -lpthread)

$CC $SANITIZER_FLAGS $DEBUG_FLAGS -c -x c "$STANDALONE_FUZZ_MAIN" -o "$FB/standalone_main.o"
$CXX $SANITIZER_FLAGS $DEBUG_FLAGS -c "$SRC/mayhem/lsan_off.cc" -o "$FB/lsan_off.o"

for h in bam_loader egg pnmimage texture multifile prc dcfile flt xfile lwo obj dxf wav flac; do
  src="$SRC/mayhem/harnesses/fuzz_$h.cc"
  # panda3d is built with -fno-rtti; the harness must match (no typeinfo symbols in the libs).
  CXXF=(-std=c++17 -fno-rtti $SANITIZER_FLAGS $UBSAN_RELAX $DEBUG_FLAGS "${INCS[@]}")
  $CXX "${CXXF[@]}" -c "$src" -o "$FB/fuzz_$h.o"
  $CXX "${CXXF[@]}" $LIB_FUZZING_ENGINE "$FB/fuzz_$h.o" "$FB/lsan_off.o" "${LIBS[@]}" \
    -o "$SRC/fuzz_$h"
  $CXX "${CXXF[@]}" "$FB/standalone_main.o" "$FB/fuzz_$h.o" "$FB/lsan_off.o" "${LIBS[@]}" \
    -o "$SRC/fuzz_$h-standalone"
done

# 2) Oracle tools with the project's NORMAL flags (no sanitizers, no -gdwarf-3).
TB="$SRC/mayhem/build-test"
cmake -S "$SRC" -B "$TB" "${CMAKE_OPTS[@]}" \
  -DCMAKE_C_FLAGS="$COVERAGE_FLAGS" -DCMAKE_CXX_FLAGS="$COVERAGE_FLAGS"
cmake --build "$TB" -j"$MAYHEM_JOBS" --target multify egg2bam bam2egg bam-info egg-trans p3pnmimagetypes

# Test-only image driver (normal flags, linked against the normal build): the static image-info
# never registers the image types, so test.sh checks PNMImage through this instead.
TINCS=(-I"$TB/include")
while IFS= read -r d; do TINCS+=(-I"$d"); done < <(
  find "$SRC/dtool/src" "$SRC/panda/src" -mindepth 1 -maxdepth 1 -type d ! -name parser-inc | sort
  find "$TB/cmake" -name '*.h' -exec dirname {} \; | sort -u)
$CXX -std=c++17 -fno-rtti $COVERAGE_FLAGS "${TINCS[@]}" "$SRC/mayhem/tests/p3imgcheck.cxx" \
  -Wl,--start-group "$TB"/lib/*.a -Wl,--end-group -lz -ldl -lpthread -o "$TB/bin/p3imgcheck"
