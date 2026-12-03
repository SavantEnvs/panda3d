// Converts the input with pandatool's ObjToEggConverter (the reader behind obj-to-egg).
#include "fuzz_converter.h"
#include "objToEggConverter.h"
#include "config_objegg.h"

static std::string g_path;

extern "C" int LLVMFuzzerInitialize(int *, char ***) {
  p3fuzz_config();
  init_libegg();
  init_libobjegg();
  g_path = p3fuzz_input_path("obj");
  return 0;
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
  return p3fuzz_convert<ObjToEggConverter>(g_path, data, size);
}
