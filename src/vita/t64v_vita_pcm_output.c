#include "t64v_vita_pcm_output.h"
#include <psp2/audioout.h>

int t64v_vita_pcm_open(T64VVitaPcmOutput *output, int block_frames)
{
    if (!output || output->block_frames || block_frames < SCE_AUDIO_MIN_LEN ||
        block_frames > SCE_AUDIO_MAX_LEN || block_frames % SCE_AUDIO_MIN_LEN)
        return -1;
    const int port = sceAudioOutOpenPort(SCE_AUDIO_OUT_PORT_TYPE_MAIN, block_frames,
                                        48000, SCE_AUDIO_OUT_MODE_STEREO);
    if (port < 0)
        return port;
    *output = (T64VVitaPcmOutput){.port = port, .block_frames = block_frames};
    return 0;
}

int t64v_vita_pcm_write(const T64VVitaPcmOutput *output, const int16_t *samples, size_t frames)
{
    if (!output || !output->block_frames || !samples || frames != (size_t)output->block_frames)
        return -1;
    return sceAudioOutOutput(output->port, samples);
}

int t64v_vita_pcm_drain(const T64VVitaPcmOutput *output)
{
    if (!output || !output->block_frames)
        return -1;
    return sceAudioOutOutput(output->port, NULL);
}

int t64v_vita_pcm_close(T64VVitaPcmOutput *output)
{
    if (!output)
        return -1;
    if (!output->block_frames)
        return 0;
    const int rc = sceAudioOutReleasePort(output->port);
    if (!rc)
        *output = (T64VVitaPcmOutput){0};
    return rc;
}
