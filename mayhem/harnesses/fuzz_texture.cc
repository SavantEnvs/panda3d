// Reads the input as a texture container through the public Texture readers:
// first byte % 3 selects DDS (read_dds), KTX (read_ktx) or TXO (read_txo, a bam stream).
#include "fuzz_common.h"
#include "texturePool.h"
#include "modelPool.h"
#include "config_pgraph.h"
#include "texture.h"
#include <sstream>

extern "C" int LLVMFuzzerInitialize(int *, char ***) {
  p3fuzz_config();
  init_libpgraph();
  return 0;
}

// TexturePool and ModelPool are process-wide caches keyed by filename (the input names the
// texture files), so drop everything they hold before the next input.
static void p3fuzz_release_pools() {
  TexturePool::release_all_textures();
  ModelPool::release_all_models();
}

static int fuzz_one(const uint8_t *data, size_t size) {
  if (size < 1) return -1;
  std::istringstream in(std::string((const char *)data + 1, size - 1));
  PT(Texture) tex = new Texture("fuzz");
  bool ok = false;
  switch (data[0] % 3) {
  case 0: ok = tex->read_dds(in, "input.dds"); break;
  case 1: ok = tex->read_ktx(in, "input.ktx"); break;
  default: ok = tex->read_txo(in, "input.txo"); break;
  }
  if (ok) {
    tex->get_ram_image();
  }
  return 0;
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
  int r = fuzz_one(data, size);
  p3fuzz_release_pools();
  return r;
}
