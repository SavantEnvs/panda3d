// Converts the input with pandatool's XFileToEggConverter (the reader behind xfile-to-egg).
#include "fuzz_converter.h"
#include "xFileToEggConverter.h"
#include "config_xfile.h"

static std::string g_path;

extern "C" int LLVMFuzzerInitialize(int *, char ***) {
  p3fuzz_config();
  init_libegg();
  init_libxfile();
  g_path = p3fuzz_input_path("x");
  return 0;
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
  return p3fuzz_convert<XFileToEggConverter>(g_path, data, size);
}
