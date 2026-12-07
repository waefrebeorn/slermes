/* gate: _probe_audio_duration */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern int gw_wav_duration_core(const unsigned char *data, size_t len, double *out_secs);
extern void gw_format_duration(double seconds, char *out, size_t out_size);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_probe_audio_duration");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        json_t *fv = fx ? json_obj_get(fx, "frames") : NULL;
        json_t *rv = fx ? json_obj_get(fx, "rate") : NULL;
        json_t *bv = fx ? json_obj_get(fx, "block_align") : NULL;
        unsigned int frames = fv && fv->type == JSON_NUMBER ? (unsigned int)fv->num_val : 0;
        unsigned int rate = rv && rv->type == JSON_NUMBER ? (unsigned int)rv->num_val : 0;
        unsigned int balign = bv && bv->type == JSON_NUMBER ? (unsigned int)bv->num_val : 1;
        unsigned int data_bytes = frames * balign;
        unsigned char wav[128];
        memset(wav, 0, sizeof(wav));
        memcpy(wav, "RIFF", 4);
        memcpy(wav + 8, "WAVE", 4);
        memcpy(wav + 12, "fmt ", 4);
        wav[16] = 16;
        wav[20] = 1;
        wav[22] = 1;
        wav[24] = rate & 0xFF; wav[25] = (rate >> 8) & 0xFF; wav[26] = (rate >> 16) & 0xFF; wav[27] = (rate >> 24) & 0xFF;
        wav[32] = balign & 0xFF; wav[33] = (balign >> 8) & 0xFF;
        memcpy(wav + 36, "data", 4);
        wav[40] = data_bytes & 0xFF; wav[41] = (data_bytes >> 8) & 0xFF;
        wav[42] = (data_bytes >> 16) & 0xFF; wav[43] = (data_bytes >> 24) & 0xFF;
        double secs = 0.0;
        int ok = gw_wav_duration_core(wav, 44, &secs);
        char pack[128];
        if (!ok) {
            snprintf(pack, sizeof(pack), "none");
        } else {
            char dur[64];
            gw_format_duration(secs, dur, sizeof(dur));
            snprintf(pack, sizeof(pack), "%s", dur);
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_probe_audio_duration");
    }
    return 0;
}
