// Converts the input with pandatool's FltToEggConverter (the reader behind flt-to-egg).
#include "fuzz_converter.h"
#include "fltToEggConverter.h"
#include "config_flt.h"

static std::string g_path;

extern "C" int LLVMFuzzerInitialize(int *, char ***) {
  p3fuzz_config();
  init_libegg();
  init_libflt();
  g_path = p3fuzz_input_path("flt");
  return 0;
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
  return p3fuzz_convert<FltToEggConverter>(g_path, data, size);
}
