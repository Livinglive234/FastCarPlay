#ifndef SRC_AUDIO_GAIN
#define SRC_AUDIO_GAIN

#include <atomic>

// Per-stream gain (0..1) set over the control socket (`gain main|aux <value>`), applied to the
// PCM before it is queued. Lets the host set nav (aux) and assistant (main) levels relative to
// the music without touching the system volume.
namespace AudioGain
{
    inline std::atomic<float> main{1.0f};
    inline std::atomic<float> aux{1.0f};
}

#endif /* SRC_AUDIO_GAIN */
