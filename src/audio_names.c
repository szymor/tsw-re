#include "audio.h"
#include "audio_names.h"

#include <stddef.h>

/* soundplay (0x47c2bc): state[0x5a] -> \midi\<name>.mid. */
const char *audio_bgm_name(int id)
{
    static const char *const NAMES[] = {
        [5] = "b_067xgw", [6] = "b_058xgw", [7] = "a_008xgw",
        [8] = "a_118xgw", [9] = "a_019xgw", [10] = "b_018xgw",
        [11] = "a_050xgw", [12] = "a_085xgw", [13] = "a_032xgw",
        [14] = "a_046xgw", [15] = "a_005xgw", [16] = "a_007xgw",
        [17] = "b_110xgw", [18] = "a_023xgw", [19] = "b_117xgw",
        [20] = "b_014xgw", [21] = "a_027xgw",
    };
    if (id < 5 || id > 21)
        return NULL;
    return NAMES[id];
}

/* Op 0x01's index -> the WAV its MediaPlayer holds (syokidata2 opens
 * MediaPlayer1..4; cases 7..10 open MediaPlayer6). */
const char *audio_sound_name(int index)
{
    switch (index) {
    case 1: return "open.wav";
    case 2: return "get.wav";
    case 3: return "taisen.wav";
    case 4: return "zeno.wav";
    case 7: return "3f.wav";
    case 8: return "20f.wav";
    case 9: return "kai.wav";
    case 10: return "kai2.wav";
    default: return NULL;
    }
}
