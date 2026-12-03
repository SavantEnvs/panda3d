// Test-only driver for mayhem/test.sh (built with the project's normal flags): reads an image
// through PNMImage with the image types registered, prints "<x> <y> <channels>", writes it to
// a second format and reads it back, and prints "roundtrip ok" only if every pixel matches.
#include "config_pnmimagetypes.h"
#include "pnmImage.h"
#include "filename.h"
#include <cstdio>

int main(int argc, char **argv) {
  if (argc != 3) {
    fprintf(stderr, "usage: p3imgcheck <in> <out>\n");
    return 2;
  }
  init_libpnmimagetypes();
  PNMImage a;
  if (!a.read(Filename::from_os_specific(argv[1]))) {
    fprintf(stderr, "cannot read %s\n", argv[1]);
    return 1;
  }
  printf("%d %d %d\n", a.get_x_size(), a.get_y_size(), a.get_num_channels());
  if (!a.write(Filename::from_os_specific(argv[2]))) {
    fprintf(stderr, "cannot write %s\n", argv[2]);
    return 1;
  }
  PNMImage b;
  if (!b.read(Filename::from_os_specific(argv[2]))) {
    fprintf(stderr, "cannot re-read %s\n", argv[2]);
    return 1;
  }
  if (b.get_x_size() != a.get_x_size() || b.get_y_size() != a.get_y_size()) {
    fprintf(stderr, "size changed\n");
    return 1;
  }
  for (int y = 0; y < a.get_y_size(); ++y) {
    for (int x = 0; x < a.get_x_size(); ++x) {
      if (a.get_red_val(x, y) != b.get_red_val(x, y) ||
          a.get_green_val(x, y) != b.get_green_val(x, y) ||
          a.get_blue_val(x, y) != b.get_blue_val(x, y)) {
        fprintf(stderr, "pixel (%d,%d) changed\n", x, y);
        return 1;
      }
    }
  }
  printf("roundtrip ok\n");
  return 0;
}
