// Decodes the input as an image with PNMImage::read(istream), using the built-in
// PNMFileTypes (BMP, TGA, SGI, PNM, PFM, IMG, SoftImage, stb_image: PNG/JPEG/PSD/HDR/GIF...).
// The first byte picks a filename hint, because TGA and IMG have no magic number and are
// only selected by extension; the rest is the image data.
#include "fuzz_common.h"
#include "config_pnmimagetypes.h"
#include "pnmImage.h"
#include "pnmImageHeader.h"
#include "pfmFile.h"
#include <sstream>

static const char *const kNames[] = {
  "", "input.tga", "input.img", "input.bmp", "input.sgi", "input.pnm",
  "input.pfm", "input.soft", "input.png", "input.jpg", "input.hdr", "input.psd",
};

extern "C" int LLVMFuzzerInitialize(int *, char ***) {
  p3fuzz_config();
  init_libpnmimagetypes();
  return 0;
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
  if (size < 1) return -1;
  const char *name = kNames[data[0] % (sizeof(kNames) / sizeof(kNames[0]))];
  std::string body((const char *)data + 1, size - 1);

  {
    std::istringstream in(body);
    PNMImage img;
    if (img.read(in, name)) {
      img.get_average_xel();
    }
  }
  {
    std::istringstream in(body);
    PfmFile pfm;
    pfm.read(in, name);
  }
  return 0;
}
