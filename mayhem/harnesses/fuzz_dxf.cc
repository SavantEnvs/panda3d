// Converts the input with pandatool's DXFToEggConverter (the reader behind dxf-to-egg).
#include "fuzz_converter.h"
#include "dxfToEggConverter.h"


static std::string g_path;

extern "C" int LLVMFuzzerInitialize(int *, char ***) {
  p3fuzz_config();
  init_libegg();
  
  g_path = p3fuzz_input_path("dxf");
  return 0;
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
  return p3fuzz_convert<DXFToEggConverter>(g_path, data, size);
}
