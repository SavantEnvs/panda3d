// Decodes the input as FLAC with the dr_flac decoder panda3d vendors and builds into
// libp3movies (panda/src/movies/dr_flac.h, implemented in flacAudioCursor.cxx). The calls are
// the ones FlacAudioCursor makes: open with metadata (iterating the Vorbis comments as its
// cb_meta_proc does), then read s16 PCM frames until the stream ends.
//
// Not through FlacAudio::open(): FlacAudioCursor's constructor dereferences _drflac after
// drflac_open_with_metadata() returns nullptr (flacAudioCursor.cxx:116, no return after the
// error), so every input that is not a valid FLAC stream, the empty input included, crashes
// there and libFuzzer never iterates. That upstream bug is reported in the PR instead.
#include <cstdint>
#include <cstdlib>
#include <vector>
extern "C" {
#include "dr_flac.h"
}

static void p3fuzz_meta(void *, drflac_metadata *meta) {
  if (meta->type == DRFLAC_METADATA_BLOCK_TYPE_VORBIS_COMMENT) {
    drflac_vorbis_comment_iterator iter;
    drflac_init_vorbis_comment_iterator(&iter, meta->data.vorbis_comment.commentCount,
                                        meta->data.vorbis_comment.pComments);
    drflac_uint32 len;
    while (drflac_next_vorbis_comment(&iter, &len) != nullptr) {
    }
  }
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
  drflac *flac = drflac_open_memory_with_metadata(data, size, &p3fuzz_meta, nullptr, nullptr);
  if (flac == nullptr) {
    return 0;
  }
  // Fixed ~4096-sample buffer, one frame minimum (as MovieAudioCursor::read_samples does).
  unsigned channels = flac->channels ? flac->channels : 1;
  drflac_uint64 frames = channels >= 4096 ? 1 : 4096 / channels;
  std::vector<drflac_int16> buf((size_t)frames * channels);
  while (drflac_read_pcm_frames_s16(flac, frames, buf.data()) > 0) {
  }
  drflac_close(flac);
  return 0;
}
