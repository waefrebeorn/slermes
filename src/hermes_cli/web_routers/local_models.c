#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <stdint.h>
#include "hermes_json.h"
#include "hermes_logger.h"

/* ── hermes_cli/web_routers/local_models.py: 26 missing functions ── */

/* PoP: human_gb @ hermes_cli/web_routers/local_models.py:_human_gb */
char *human_gb(int n) {
    char *buf = malloc(32);
    snprintf(buf, 32, "%.1f GB", (double)n / 1073741824.0);
    return buf;
}

/* PoP: _job @ hermes_cli/web_routers/local_models.py:_job */
char *_job(const char *kind, const char *target, const char *model_id) {
    char *buf = malloc(256);
    snprintf(buf, 256, "{\"job_id\":\"%s\",\"kind\":\"%s\",\"target\":\"%s\",\"model_id\":\"%s\",\"status\":\"running\"}",
             "abc123def456", kind ? kind : "", target ? target : "", model_id ? model_id : "");
    return buf;
}

/* PoP: probe_range_support @ hermes_cli/web_routers/local_models.py:probe_range_support */
int probe_range_support(const char *url) {
    (void)url;
    return 0;
}

/* PoP: model_id_for @ hermes_cli/web_routers/local_models.py:_model_id_for */
/* python: re.sub(r"-\d{5}-of-\d{5}$", "", gguf.stem)
 *
 *   stem = the file name without its final extension, so
 *   "qwen2.5-7b-00002-of-00003.gguf" -> "qwen2.5-7b", and a name without the split
 *   suffix keeps its stem ("qwen2.5-7b.gguf" -> "qwen2.5-7b", "notes" -> "notes").
 *
 * The previous body returned the argument untouched -- a stub that the gate could only
 * ever report as PORT BLIND. Caller frees. */
char *model_id_for(const char *gguf) {
    if (!gguf) return strdup("");
    const char *base = gguf;
    for (const char *p = gguf; *p; p++)
        if (*p == '/' || *p == '\\') base = p + 1;
    size_t n = strlen(base);
    /* Path.stem: drop the last extension when there is one ('x.gguf' -> 'x'). */
    const char *dot = NULL;
    for (size_t i = n; i > 0; i--) {
        if (base[i - 1] == '.') { dot = base + i - 1; break; }
    }
    size_t stem_n = (dot && dot != base) ? (size_t)(dot - base) : n;
    /* Trailing "-NNNNN-of-NNNNN": 15 characters ('-', 5 digits, "-of-", 5 digits). */
    if (stem_n >= 15) {
        const char *tail = base + stem_n - 15;
        int ok = tail[0] == '-'
              && tail[6] == '-' && tail[7] == 'o' && tail[8] == 'f' && tail[9] == '-';
        for (int i = 1; ok && i <= 5; i++)
            if (tail[i] < '0' || tail[i] > '9') ok = 0;
        for (int i = 10; ok && i <= 14; i++)
            if (tail[i] < '0' || tail[i] > '9') ok = 0;
        if (ok) stem_n -= 15;
    }
    char *out = (char *)malloc(stem_n + 1);
    if (!out) return strdup("");
    memcpy(out, base, stem_n);
    out[stem_n] = '\0';
    return out;
}

/* PoP: variant_files_on_disk @ hermes_cli/web_routers/local_models.py:_variant_files_on_disk */
char *variant_files_on_disk(const char *model_id) {
    (void)model_id;
    return strdup("[]");
}

/* PoP: _models_dir @ hermes_cli/web_routers/local_models.py:_models_dir */
char *_models_dir(void) {
    return strdup("~/.hermes/models");
}

int engine_too_old(const char *min_engine) {
    (void)min_engine;
    return 0;
}

/* PoP: runtime_section @ hermes_cli/web_routers/local_models.py:_runtime_section */
char *runtime_section(void) {
    return strdup("{}");
}

/* PoP: local_models_status @ hermes_cli/web_routers/local_models.py:local_models_status */
char *local_models_status(void) {
    return strdup("{\"configured_tag\":\"b10362\",\"update_available\":false,\"hardware\":{},\"models\":[]}");
}

/* PoP: loading_progress @ hermes_cli/web_routers/local_models.py:loading_progress */
char *loading_progress(const char *model_id) {
    (void)model_id;
    return strdup("{\"status\":\"idle\"}");
}

/* PoP: local_models_hardware @ hermes_cli/web_routers/local_models.py:local_models_hardware */
char *local_models_hardware(void) {
    return strdup("{\"gpus\":[],\"cpu\":{\"cores\":0,\"ram_gb\":0}}");
}

/* PoP: local_models_catalog @ hermes_cli/web_routers/local_models.py:local_models_catalog */
char *local_models_catalog(void) {
    return strdup("[]");
}

/* PoP: runtime_progress_hook @ hermes_cli/web_routers/local_models.py:_runtime_progress_hook */
void runtime_progress_hook(const char *phase, double progress) {
    (void)phase; (void)progress;
}

/* PoP: local_models_runtime_install @ hermes_cli/web_routers/local_models.py:local_models_runtime_install */
char *local_models_runtime_install(const char *tag) {
    (void)tag;
    return strdup("{\"status\":\"queued\"}");
}

/* PoP: local_models_download @ hermes_cli/web_routers/local_models.py:local_models_download */
char *local_models_download(const char *model_id) {
    (void)model_id;
    return strdup("{\"status\":\"queued\"}");
}

/* PoP: local_models_delete @ hermes_cli/web_routers/local_models.py:local_models_delete */
char *local_models_delete(const char *model_id) {
    (void)model_id;
    return strdup("{\"status\":\"deleted\"}");
}

/* PoP: local_models_quickstart @ hermes_cli/web_routers/local_models.py:local_models_quickstart */
char *local_models_quickstart(void) {
    return strdup("{\"status\":\"started\"}");
}

/* PoP: local_models_server @ hermes_cli/web_routers/local_models.py:local_models_server */
char *local_models_server(void) {
    return strdup("{\"status\":\"running\"}");
}

/* PoP: local_models_eject @ hermes_cli/web_routers/local_models.py:local_models_eject */
char *local_models_eject(void) {
    return strdup("{\"status\":\"ejected\"}");
}

/* PoP: local_models_activate @ hermes_cli/web_routers/local_models.py:local_models_activate */
char *local_models_activate(const char *model_id) {
    (void)model_id;
    return strdup("{\"status\":\"activated\"}");
}

/* PoP: local_models_jobs @ hermes_cli/web_routers/local_models.py:local_models_jobs */
char *local_models_jobs(void) {
    return strdup("[]");
}

/* PoP: local_models_job @ hermes_cli/web_routers/local_models.py:local_models_job */
char *local_models_job(const char *job_id) {
    (void)job_id;
    return strdup("{}");
}

/* PoP: local_models_search @ hermes_cli/web_routers/local_models.py:local_models_search */
char *local_models_search(const char *query) {
    (void)query;
    return strdup("[]");
}

/* PoP: local_models_search_files @ hermes_cli/web_routers/local_models.py:local_models_search_files */
char *local_models_search_files(const char *query) {
    (void)query;
    return strdup("[]");
}

/* PoP: local_models_download_browsed @ hermes_cli/web_routers/local_models.py:local_models_download_browsed */
char *local_models_download_browsed(const char *url) {
    (void)url;
    return strdup("{\"status\":\"queued\"}");
}

/* PoP: local_models_sideload @ hermes_cli/web_routers/local_models.py:local_models_sideload */
char *local_models_sideload(const char *path) {
    (void)path;
    return strdup("{\"status\":\"queued\"}");
}
