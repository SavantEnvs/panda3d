// Shared setup for the panda3d fuzz harnesses.
#pragma once
#include "load_prc_file.h"
#include <cstdlib>
#include <string>
#include <unistd.h>

// Quiet notify output and turn off the on-disk model cache, so each input's result depends
// only on that input (no cache entries carried between iterations).
static inline void p3fuzz_config() {
  load_prc_file_data("fuzz-harness",
                     "notify-level fatal\n"
                     "model-cache-dir\n"
                     "model-cache-textures 0\n"
                     "audio-library-name null\n");
}

// A private scratch directory under $TMPDIR (fallback /tmp).
static inline std::string p3fuzz_scratch_dir() {
  const char *t = getenv("TMPDIR");
  std::string tmpl = std::string((t && *t) ? t : "/tmp") + "/p3fuzzXXXXXX";
  if (mkdtemp(&tmpl[0]) == nullptr) {
    abort();
  }
  return tmpl;
}
