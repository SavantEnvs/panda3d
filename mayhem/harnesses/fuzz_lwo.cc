// Converts the input with pandatool's LwoToEggConverter (the reader behind lwo-to-egg).
#include "fuzz_converter.h"
#include "lwoToEggConverter.h"
#include "config_lwo.h"

static std::string g_path;

extern "C" int LLVMFuzzerInitialize(int *, char ***) {
  p3fuzz_config();
  init_libegg();
  init_liblwo();
  g_path = p3fuzz_input_path("lwo");
  return 0;
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
  return p3fuzz_convert<LwoToEggConverter>(g_path, data, size);
}
