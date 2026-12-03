#define WITHIN_PANDA 1
// Parses the input as a .dc distributed-class definition file (direct/src/dcparser grammar),
// then computes its hash and writes it back out, as the DC tools do.
#include "fuzz_common.h"
#include "dcFile.h"
#include <sstream>

extern "C" int LLVMFuzzerInitialize(int *, char ***) {
  p3fuzz_config();
  return 0;
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
  std::istringstream in(std::string((const char *)data, size));
  DCFile dc;
  if (!dc.read(in, "input.dc")) {
    return 0;
  }
  dc.get_hash();
  std::ostringstream out;
  dc.write(out, false);
  return 0;
}
