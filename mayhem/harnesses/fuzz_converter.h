// Shared body of the pandatool converter targets: the input is written to a scratch file with
// the format's extension and handed to the converter's own convert_file(), as `<fmt>2egg` does;
// the resulting egg tree is then serialized.
#pragma once
#include "fuzz_common.h"
#include "config_egg.h"
#include "eggData.h"
#include "filename.h"
#include "pointerTo.h"
#include <cstdio>
#include <sstream>

static inline std::string p3fuzz_input_path(const char *ext) {
  return p3fuzz_scratch_dir() + "/input." + ext;
}

template <class Converter>
static int p3fuzz_convert(const std::string &path, const uint8_t *data, size_t size) {
  FILE *f = fopen(path.c_str(), "wb");
  if (f == nullptr) abort();
  fwrite(data, 1, size, f);
  fclose(f);

  PT(EggData) egg = new EggData;
  {
    Converter conv;
    conv.set_egg_data(egg);
    if (conv.convert_file(Filename::from_os_specific(path))) {
      std::ostringstream out;
      egg->write_egg(out);
    }
  }
  return 0;
}
