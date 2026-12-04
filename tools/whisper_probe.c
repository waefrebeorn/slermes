/* whisper_probe -- load a GGUF whisper model with the pure-C11 loader and report what it found.
 *
 * This exists because "the model loads" is a claim the shipped code makes while returning an
 * empty transcript: c11_whisper_full() computes a mel spectrogram and stops. Printing the
 * dimensions and tensor count the loader actually parsed is the difference between a loader that
 * works and one that silently reads zeros.
 */
#include <stdio.h>
#include <stdlib.h>
#include "c11_whisper.h",
#include "c11_whisper_internal.h",

int main(int argc, char **argv) {
    if (argc < 2) { fprintf(stderr, "usage: whisper_probe <model.gguf>\n"); return 2; }
    c11_whisper_ctx_t *ctx = c11_whisper_init_from_file(argv[1]);
    if (!ctx) { printf("LOAD_FAILED %s|\n", argv[1]); return 1; }
    const struct c11_whisper_model *m = &ctx->model;
    printf("n_mel=%d n_vocab=%d n_audio_ctx=%d n_audio_state=%d n_audio_head=%d n_audio_layer=%d\n",
           m->n_mel, m->n_vocab, m->n_audio_ctx, m->n_audio_state, m->n_audio_head, m->n_audio_layer);
    printf("n_text_ctx=%d n_text_state=%d n_text_head=%d n_text_layer=%d\n",
           m->n_text_ctx, m->n_text_state, m->n_text_head, m->n_text_layer);
    printf("tensors=%d kvs=%d|\n", (int)m->gguf.n_tensors, (int)m->gguf.n_kv);
    c11_whisper_free(ctx);
    return 0;
}
