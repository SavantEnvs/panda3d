// Shared body of the audio decoder targets: the input is written to a scratch file with the
// format's extension and opened the way the engine opens sound files, MovieAudio::get(filename)
// (MovieTypeRegistry picks the decoder by extension) then open(); every sample is decoded.
#pragma once
#include "fuzz_common.h"
#include "config_movies.h"
#include "movieAudio.h"
#include "movieAudioCursor.h"
#include "filename.h"
#include <cstdio>
#include <vector>

static inline std::string p3fuzz_audio_path(const char *ext) {
  return p3fuzz_scratch_dir() + "/input." + ext;
}

static inline int p3fuzz_decode_audio(const std::string &path, const uint8_t *data, size_t size) {
  FILE *f = fopen(path.c_str(), "wb");
  if (f == nullptr) abort();
  fwrite(data, 1, size, f);
  fclose(f);

  PT(MovieAudio) audio = MovieAudio::get(Filename::from_os_specific(path));
  if (audio == nullptr) abort();  // the extension is registered by init_libmovies()
  PT(MovieAudioCursor) cursor = audio->open();
  if (cursor == nullptr) {
    return 0;
  }
  int channels = cursor->audio_channels();
  if (channels <= 0) {
    return 0;
  }
  // read_samples(n, buf) fills n * channels interleaved samples; keep the buffer at a fixed
  // ~4096 samples (one sample frame minimum), as MovieAudioCursor::read_samples(int, Datagram*) does.
  int frames = channels >= 4096 ? 1 : 4096 / channels;
  std::vector<int16_t> buf((size_t)frames * channels);
  while (cursor->read_samples(frames, buf.data()) > 0) {
  }
  return 0;
}
