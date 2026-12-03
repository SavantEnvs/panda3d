#!/usr/bin/env bash
# mayhem/test.sh — known-answer functional checks of panda3d's own tools (built by build.sh with
# the project's normal flags in mayhem/build-test): multifile round trip, egg -> bam -> egg
# round trip, egg-trans, and an SGI -> BMP image round trip (mayhem/tests/p3imgcheck.cxx). Each check compares tool output
# against values known for the committed input files, so a no-op program fails.
set -uo pipefail
[ -n "${SOURCE_DATE_EPOCH:-}" ] || unset SOURCE_DATE_EPOCH
: "${SRC:=/mayhem}"
cd "$SRC"

emit_ctrf() {
  local tool="$1" passed="$2" failed="$3" skipped="${4:-0}" pending="${5:-0}" other="${6:-0}"
  local tests=$(( passed + failed + skipped + pending + other ))
  cat > "${CTRF_REPORT:-$SRC/ctrf-report.json}" <<JSON
{
  "results": {
    "tool": { "name": "$tool" },
    "summary": {
      "tests": $tests,
      "passed": $passed,
      "failed": $failed,
      "pending": $pending,
      "skipped": $skipped,
      "other": $other
    }
  }
}
JSON
  printf 'CTRF {"results":{"tool":{"name":"%s"},"summary":{"tests":%d,"passed":%d,"failed":%d,"pending":%d,"skipped":%d,"other":%d}}}\n' \
    "$tool" "$tests" "$passed" "$failed" "$pending" "$skipped" "$other"
  [ "$failed" -eq 0 ]
}

BIN="$SRC/mayhem/build-test/bin"
for t in multify egg2bam bam2egg bam-info egg-trans p3imgcheck; do
  if [ ! -x "$BIN/$t" ]; then
    echo "missing $BIN/$t — mayhem/build.sh did not build the oracle tools" >&2
    emit_ctrf "panda3d-tools" 0 1 0
    exit 1
  fi
done

W="$(mktemp -d "${TMPDIR:-/tmp}/p3test.XXXXXX")"
trap 'rm -rf "$W"' EXIT
export PRC_PATH="$W"   # no Config.prc lookup surprises
passed=0; failed=0
check() {  # check <name> <command...>
  local name="$1"; shift
  if ( "$@" ) > "$W/$name.log" 2>&1; then
    echo "PASS $name"; passed=$((passed + 1))
  else
    echo "FAIL $name"; sed 's/^/    /' "$W/$name.log" | tail -20; failed=$((failed + 1))
  fi
}

cp "$SRC/models/box.egg" "$W/box.egg"
cp "$SRC/models/maps/smiley.rgb" "$W/smiley.rgb"

t_multify_roundtrip() {
  cd "$W" && rm -rf mf && mkdir mf && cd mf
  cp ../box.egg ../smiley.rgb .
  "$BIN/multify" -c -f ../t.mf box.egg smiley.rgb
  "$BIN/multify" -t -f ../t.mf > ../list.txt
  grep -qx 'box.egg' ../list.txt && grep -qx 'smiley.rgb' ../list.txt
  [ "$(wc -l < ../list.txt)" -eq 2 ]
  rm -rf ../x && mkdir ../x && cd ../x
  "$BIN/multify" -x -f ../t.mf
  cmp ../box.egg box.egg && cmp ../smiley.rgb smiley.rgb
}
t_multify_compressed() {
  cd "$W" && rm -rf z && mkdir z && cd z
  cp ../box.egg .
  "$BIN/multify" -c -z -f ../tz.mf box.egg
  rm box.egg
  "$BIN/multify" -x -f ../tz.mf
  cmp ../box.egg box.egg
}
t_egg_bam_egg() {
  "$BIN/egg2bam" -o "$W/box.bam" "$W/box.egg"
  "$BIN/bam-info" -ls "$W/box.bam" > "$W/bi.txt"
  grep -q 'GeomNode box (1 geoms)' "$W/bi.txt"
  grep -q '24 vertices, 24 normals, 0 colors, 24 texture coordinates' "$W/bi.txt"
  grep -q '12 of these are on 6 tristrips' "$W/bi.txt"
  "$BIN/bam2egg" -o "$W/rt.egg" "$W/box.bam"
  grep -q '<VertexPool>' "$W/rt.egg"
  [ "$(grep -c '<Vertex>' "$W/rt.egg")" -eq 24 ]
}
t_egg_trans() {
  "$BIN/egg-trans" -o "$W/tr.egg" "$W/box.egg"
  [ "$(grep -c '<Vertex>' "$W/tr.egg")" -eq "$(grep -c '<Vertex>' "$W/box.egg")" ]
  [ "$(grep -c '<Polygon>' "$W/tr.egg")" -eq 6 ]
}

t_image_rgb_bmp() {
  # smiley.rgb is a 512x256 RGB SGI image (RLE); its pixels must survive an SGI -> BMP -> read trip.
  "$BIN/p3imgcheck" "$W/smiley.rgb" "$W/smiley.bmp" > "$W/img.txt"
  [ "$(sed -n 1p "$W/img.txt")" = "512 256 3" ]
  [ "$(sed -n 2p "$W/img.txt")" = "roundtrip ok" ]
  [ "$(head -c 2 "$W/smiley.bmp")" = "BM" ]
}

check multify_roundtrip t_multify_roundtrip
check multify_compressed t_multify_compressed
check egg_bam_egg t_egg_bam_egg
check egg_trans t_egg_trans
check image_rgb_bmp t_image_rgb_bmp

emit_ctrf "panda3d-tools" "$passed" "$failed" 0
