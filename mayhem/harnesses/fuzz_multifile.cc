// Opens the input as a Panda3D Multifile archive (the .mf format multify reads) and extracts
// every subfile, as `multify -x` does.
#include "fuzz_common.h"
#include "config_express.h"
#include "multifile.h"
#include "pointerTo.h"
#include "streamWrapper.h"
#include <sstream>

extern "C" int LLVMFuzzerInitialize(int *, char ***) {
  p3fuzz_config();
  // Panda's own switch (config_prc.cxx "assert-abort"): a failed nassert aborts instead of
  // returning. Multifile::Subfile::read_index's nassertr (multifile.cxx:2487) otherwise returns
  // its non-zero fpos and Multifile::read_index loops on it forever; with this the failed
  // assertion is reported once, as an abort with its message. Set before the Multifile is opened.
  load_prc_file_data("fuzz-multifile", "assert-abort 1\n");
  init_libexpress();
  return 0;
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
  std::istringstream *in = new std::istringstream(std::string((const char *)data, size));
  IStreamWrapper *wrapper = new IStreamWrapper(in, true);
  PT(Multifile) mf = new Multifile;
  if (!mf->open_read(wrapper, true)) {
    return 0;
  }
  int n = mf->get_num_subfiles();
  for (int i = 0; i < n; ++i) {
    mf->get_subfile_name(i);
    mf->is_subfile_compressed(i);
    // OOM guard only (not a library contract): read_subfile() allocates the length the index
    // claims without checking it against the archive size, so a tiny input can request gigabytes.
    // That unbounded allocation is an upstream bug, recorded in the PR; skipping it here keeps the
    // run from stopping on it. size*1032 is zlib's maximum expansion, so this only skips lengths
    // no subfile of this archive can really have.
    if (mf->get_subfile_length(i) > size * 1032 + 4096) continue;
    vector_uchar buf = mf->read_subfile(i);
  }
  std::ostringstream out;
  mf->ls(out);
  mf->close();
  return 0;
}
