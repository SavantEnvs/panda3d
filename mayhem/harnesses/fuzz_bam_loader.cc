// Loads the input as a .bam model file through the public Loader (Loader::load_sync ->
// try_load_file -> LoaderFileTypeBam -> BamFile/BamReader -> every TypedWritable fillin()).
#include "fuzz_common.h"
#include "texturePool.h"
#include "modelPool.h"
#include "config_pgraph.h"
#include "loader.h"
#include "loaderOptions.h"
#include "nodePath.h"
#include "pandaNode.h"
#include "filename.h"
#include <cstdio>
#include <sstream>

static std::string g_path;

extern "C" int LLVMFuzzerInitialize(int *, char ***) {
  p3fuzz_config();
  init_libpgraph();
  g_path = p3fuzz_scratch_dir() + "/input.bam";
  return 0;
}

// TexturePool and ModelPool are process-wide caches keyed by filename (the input names the
// texture files), so drop everything they hold before the next input.
static void p3fuzz_release_pools() {
  TexturePool::release_all_textures();
  ModelPool::release_all_models();
}

static int fuzz_one(const uint8_t *data, size_t size) {
  FILE *f = fopen(g_path.c_str(), "wb");
  if (f == nullptr) abort();
  fwrite(data, 1, size, f);
  fclose(f);

  Loader *loader = Loader::get_global_ptr();
  // No RAM/disk model cache: every input is loaded fresh.
  LoaderOptions opts(LoaderOptions::LF_no_cache | LoaderOptions::LF_report_errors);
  PT(PandaNode) node = loader->load_sync(Filename::from_os_specific(g_path), opts);
  if (node != nullptr) {
    NodePath np(node);
    std::ostringstream out;
    np.ls(out);
    LPoint3 lo, hi;
    np.calc_tight_bounds(lo, hi);
    np.flatten_light();
  }
  return 0;
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
  int r = fuzz_one(data, size);
  p3fuzz_release_pools();
  return r;
}
