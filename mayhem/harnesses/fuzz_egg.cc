// Parses the input as an .egg model (egg lexer/parser), then builds a scene graph from it
// with the egg2pg EggLoader (load_egg_data) and re-serializes the egg tree.
#include "fuzz_common.h"
#include "texturePool.h"
#include "modelPool.h"
#include "config_egg.h"
#include "config_egg2pg.h"
#include "eggData.h"
#include "load_egg_file.h"
#include "pandaNode.h"
#include <sstream>

extern "C" int LLVMFuzzerInitialize(int *, char ***) {
  p3fuzz_config();
  init_libegg();
  init_libegg2pg();
  return 0;
}

// TexturePool and ModelPool are process-wide caches keyed by filename (the input names the
// texture files), so drop everything they hold before the next input.
static void p3fuzz_release_pools() {
  TexturePool::release_all_textures();
  ModelPool::release_all_models();
}

static int fuzz_one(const uint8_t *data, size_t size) {
  std::istringstream in(std::string((const char *)data, size));
  PT(EggData) egg = new EggData;
  egg->set_coordinate_system(CS_default);
  if (!egg->read(in)) {
    return 0;
  }
  std::ostringstream out;
  egg->write_egg(out);
  PT(PandaNode) node = load_egg_data(egg);
  return 0;
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
  int r = fuzz_one(data, size);
  p3fuzz_release_pools();
  return r;
}
