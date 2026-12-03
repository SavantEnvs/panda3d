// Decodes the input as a .wav file: WAV (WavAudioCursor: PCM, float, A-law, mu-law).
#include "fuzz_audio.h"

static std::string g_path;

extern "C" int LLVMFuzzerInitialize(int *, char ***) {
  p3fuzz_config();
  init_libmovies();
  g_path = p3fuzz_audio_path("wav");
  return 0;
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
  return p3fuzz_decode_audio(g_path, data, size);
}
