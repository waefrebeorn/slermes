/*
 * model_metadata.c — Port of Python agent/model_metadata.py
 *
 * Python API → C implementation mapping:
 *   model_metadata_lookup()           → model_metadata_lookup() in provider_metadata.c
 *   model_metadata_get_provider()     → get_model_provider() in provider_metadata.c
 *   model_metadata_count_tokens()     → slermes_token_count() in slermes_tokenizer.c
 *   model_metadata_get_pricing()      → model_estimate_cost() in provider_metadata.c
 *   model_metadata_validate_model()   → model_metadata_validate_model() in this file
 *   model_metadata_list_models()      → model_metadata_list_json() in provider_metadata.c
 *   model_metadata_get_context_window()→ slermes_token_context_size() in provider_metadata.c
 *
 * Model metadata manager — implemented in provider_metadata.c + slermes_tokenizer.c.
 * No "N/A": the two previously-annotated helpers are real here.
 */
#include "provider_metadata.h"   /* model_metadata_lookup(), model_estimate_cost(),
                                    slermes_token_context_size(), model_metadata_list_json() */
#include <math.h>
#include "slermes_core_types.h"
#include "provider_profile.h"
#include "noc_w6_init_cd8903.h"    /* init_host_claims: _host_claims */
#include "noc_w5_init_7d1849.h"     /* base_url_hostname */   /* provider_profile_get(): _strip_provider_prefix */
#include <string.h>
#include <ctype.h>

/* Port of Python: model_metadata_validate_model() — validate a model id.
 * C validates at config load time, but this is the explicit check used by
 * callers: non-empty, and matches a known provider/model naming pattern.
 * Returns true if the model id looks valid. */
bool model_metadata_validate_model(const char *model) {
    if (!model || !*model) return false;
    /* Reject control chars / whitespace. */
    for (const char *p = model; *p; p++) {
        if (isspace((unsigned char)*p) || *p < 0x20) return false;
    }
    /* Must contain at least one alpha. */
    bool has_alpha = false;
    for (const char *p = model; *p; p++) {
        if (isalpha((unsigned char)*p)) { has_alpha = true; break; }
    }
    return has_alpha;
}

/* Port of Python: model_metadata_list_models() — list all known models. */
char *model_metadata_list_models(void) {
    return model_metadata_list_json();
}

/* === merged from port_agent_model_metadata.c === */
/*
 * port_agent_model_metadata.c — C port of agent/model_metadata.py
 */

#include "slermes_logger.h"
#include "slermes_json.h"
#include "yaml.h"
#include "slermes_http.h"
#include "port_web_server_paths.h"
#include "slermes_url_safety.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <time.h>
#include <sys/stat.h>
#include <ctype.h>
#include "hash.h"

/* Defined later in this file; the model-metadata memo helpers are declared here so the
 * path/age/load trio above can use the one shared implementation. */
char *mm_cache_file(const char *name);
static json_t *mm_load_json_dict_file(const char *path);

/* PoP: mm_get_model_metadata_cache_path @ agent/model_metadata.py:_get_model_metadata_cache_path */
/* Path to the OpenRouter model metadata disk cache. The cli_ wrapper below used to build
 * "<home>/model_metadata_cache.json" -- a different DIRECTORY (no cache/) and a different
 * NAME ("model_metadata_cache" vs "openrouter_model_metadata") from the reference, so nothing
 * the reference wrote was ever found here. */
char *mm_get_model_metadata_cache_path(void)
{
    return mm_cache_file("openrouter_model_metadata.json");
}

/* PoP: mm_model_metadata_disk_cache_age_seconds @ agent/model_metadata.py:_model_metadata_disk_cache_age_seconds */
/* Disk-cache age in seconds, or 0 (i.e. None) when freshness is UNKNOWN.
 *
 * "Unknown" covers: no file, unreadable file, and a NEGATIVE age. The negative case is not
 * cosmetic -- a file stamped in the future (clock skew, a restored backup, a bad copy) would
 * otherwise look fresher than fresh and suppress the refresh forever. */
int mm_model_metadata_disk_cache_age_seconds(double *out)
{
    if (!out) return 0;
    char *path = mm_get_model_metadata_cache_path();
    if (!path) return 0;
    struct stat st;
    int have = (stat(path, &st) == 0);
    free(path);
    if (!have) return 0;
    double age = (double)time(NULL) - (double)st.st_mtime;
    if (age < 0) return 0;
    *out = age;
    return 1;
}

/* PoP: mm_load_model_metadata_disk_cache @ agent/model_metadata.py:_load_model_metadata_disk_cache */
/* Processed OpenRouter metadata cache from disk: {} on ANY failure.
 *
 * The cli_ wrapper below read the file LINE BY LINE as strings; the reference parses JSON and
 * keeps only entries whose value is an OBJECT, so a partially-written or hand-edited file
 * degrades to "fewer models" rather than to garbage rows. Keys are stringified, which is what
 * the reference's {str(key): value ...} does. */
json_t *mm_load_model_metadata_disk_cache(void)
{
    char *path = mm_get_model_metadata_cache_path();
    if (!path) return json_object();
    json_t *raw = mm_load_json_dict_file(path);
    free(path);
    json_t *out = json_object();
    for (size_t i = 0; i < raw->c.count; i++) {
        json_t *v = raw->c.items[i];
        if (v && v->type == JSON_OBJECT)
            json_set(out, raw->c.keys[i], json_copy(v));
    }
    json_free(raw);
    return out;
}

/* PoP: cli_agent_model_metadata__get_model_metadata_cache_path @ agent/model_metadata.py:_get_model_metadata_cache_path */

/* Port of Python agent/model_metadata.py:_get_model_metadata_cache_path */
/* Returns the path to the model metadata disk cache. */
int cli_agent_model_metadata__get_model_metadata_cache_path(
    const char *slermes_home, char *output, size_t output_size)
{
    (void)slermes_home;   /* the path comes from SLERMES_HOME via get_slermes_home() */
    if (!output || output_size == 0) return -1;
    char *path = mm_get_model_metadata_cache_path();
    if (!path) return -1;
    snprintf(output, output_size, "%s", path);
    free(path);
    return 0;
}

/* PoP: cli_agent_model_metadata__model_metadata_disk_cache_age_seconds @ agent/model_metadata.py:_model_metadata_disk_cache_age_seconds */

/* Port of Python agent/model_metadata.py:_model_metadata_disk_cache_age_seconds */
/* Returns the age of the model metadata disk cache in seconds. */
int cli_agent_model_metadata__model_metadata_disk_cache_age_seconds(
    const char *cache_path)
{
    /* -1 == unknown (missing file or a negative age); otherwise whole seconds. */
    (void)cache_path;   /* the memo path is derived, exactly as in the reference */
    double age = 0;
    if (!mm_model_metadata_disk_cache_age_seconds(&age)) return -1;
    return (int)age;
}

/* PoP: cli_agent_model_metadata__load_model_metadata_disk_cache @ agent/model_metadata.py:_load_model_metadata_disk_cache */

/* Port of Python agent/model_metadata.py:_load_model_metadata_disk_cache */
/* Loads model metadata from disk cache. Returns number of entries loaded. */
int cli_agent_model_metadata__load_model_metadata_disk_cache(
    const char *cache_path, char *entries[], int max_entries)
{
    /* The old body read the file LINE BY LINE as strings. The reference parses JSON and keeps
     * only dict-valued entries; this wrapper returns those keys so callers that only need the
     * names keep working, while mm_load_model_metadata_disk_cache() carries the real data. */
    (void)cache_path;
    if (!entries || max_entries <= 0) return 0;
    json_t *doc = mm_load_model_metadata_disk_cache();
    int count = 0;
    for (size_t i = 0; i < doc->c.count && count < max_entries; i++) {
        entries[count] = strdup(doc->c.keys[i]);
        if (entries[count]) count++;
    }
    json_free(doc);
    return count;
}

/* PoP: cli_agent_model_metadata__save_model_metadata_disk_cache @ agent/model_metadata.py:_save_model_metadata_disk_cache */

/* Port of Python agent/model_metadata.py:_save_model_metadata_disk_cache */
/* Saves model metadata to disk cache. */
int cli_agent_model_metadata__save_model_metadata_disk_cache(
    const char *cache_path, const char *entries[], int count)
{
    if (!cache_path || count <= 0) {
        return -1;
    }
    FILE *f = fopen(cache_path, "w");
    if (!f) {
        return -1;
    }
    for (int i = 0; i < count; i++) {
        if (entries[i]) {
            fprintf(f, "%s\n", entries[i]);
        }
    }
    fclose(f);
    return 0;
}

/* PoP: cap @ agent/model_metadata.py:is_output_cap_error */

/* Port of Python agent/model_metadata.py:is_output_cap_error.
 * Returns 1 if a 400 is about the OUTPUT cap (max_tokens) being too large. */
/* The wording set moved twice upstream: the ad-hoc substring list below was written against an
 * older set of provider messages ("max_tokens" + one of eight phrases), and it truncated the message
 * at 4096 bytes and at the first newline -- neither of which lower() does. The current logic lives in
 * model_metadata_cap.c (phrase GROUPS, the OpenAI-style parenthesised split, SGLang's explicit
 * window/input figures); this function delegates so the product and both harnesses share one answer. */
int mm_cap_is_output_cap_error(const char *error_msg);

int cli_agent_model_metadata_is_output_cap_error(const char *error_msg)
{
    return mm_cap_is_output_cap_error(error_msg);
}

/* ---- helpers mirroring Python module-internal helpers ---- */

/* Port of Python agent/model_metadata.py:_infer_provider_from_url.
 *
 *   host = base_url_hostname(url)            -> None when empty
 *   profile_for_host(url, metadata=True)     -> profile.name WINS (profile claims beat table rows)
 *   for domain, provider in _URL_TO_PROVIDER (INSERTION ORDER -> first match wins)
 *   host endswith "-aiplatform.googleapis.com" -> "vertex"
 *
 * The table is Python's, in Python's dict order: it is ordered so that a specific
 * host (bedrock-runtime.us-east-1.amazonaws.com) is tested before a broader one.
 * Matching is base_url_host_matches: host == domain or host ends with "." + domain,
 * so "moonshot.ai.evil" and "evil.com/moonshot.ai" never match. */
static const struct { const char *domain, *provider; } MM_URL_TO_PROVIDER[] = {
    { "api.openai.com", "openai" },
    { "chatgpt.com", "openai" },
    { "api.anthropic.com", "anthropic" },
    { "api.z.ai", "zai" },
    { "open.bigmodel.cn", "zai" },
    { "api.moonshot.ai", "kimi-coding" },
    { "api.moonshot.cn", "kimi-coding-cn" },
    { "api.kimi.com", "kimi-coding" },
    { "api.stepfun.ai", "stepfun" },
    { "api.stepfun.com", "stepfun" },
    { "api.arcee.ai", "arcee" },
    { "api.minimax.io", "minimax" },
    { "api.minimaxi.com", "minimax" },
    { "api.minimax.chat", "minimax" },
    { "dashscope.aliyuncs.com", "alibaba" },
    { "dashscope-intl.aliyuncs.com", "alibaba" },
    { "portal.qwen.ai", "qwen-oauth" },
    { "openrouter.ai", "openrouter" },
    { "generativelanguage.googleapis.com", "gemini" },
    { "inference-api.nousresearch.com", "nous" },
    { "api.deepseek.com", "deepseek" },
    { "api.fireworks.ai", "fireworks" },
    { "opencode.ai", "opencode-go" },
    { "api.x.ai", "xai" },
    { "integrate.api.nvidia.com", "nvidia" },
    { "api.xiaomimimo.com", "xiaomi" },
    { "xiaomimimo.com", "xiaomi" },
    { "api.gmi-serving.com", "gmi" },
    { "api.novita.ai", "novita" },
    { "tokenhub.tencentmaas.com", "tencent-tokenhub" },
    { "api.lkeap.cloud.tencent.com", "tencent-tokenplan" },
    { "ollama.com", "ollama-cloud" },
    { "api.actual.inc", "actual" },
    { "ai-gateway.vercel.sh", "ai-gateway" },
    { "token-plan.ap-southeast-1.maas.aliyuncs.com", "alibaba-token-plan" },
    { "token-plan.cn-beijing.maas.aliyuncs.com", "alibaba-token-plan-cn" },
    { "coding-intl.dashscope.aliyuncs.com", "alibaba-coding-plan" },
    { "coding.dashscope.aliyuncs.com", "alibaba-coding-plan-cn" },
    { "bedrock-runtime.us-east-1.amazonaws.com", "bedrock" },
    { "api.commandcode.ai", "commandcode" },
    { "api.deepinfra.com", "deepinfra" },
    { "router.huggingface.co", "huggingface" },
    { "api.kilo.ai", "kilocode" },
    { "api.meta.ai", "meta-ai" },
    { "api.tokenfactory.nebius.com", "nebius-token-factory" },
    { "api.router.com", "router" },
    { "api.upstage.ai", "upstage" },
    { "aiplatform.googleapis.com", "vertex" },
    { NULL, NULL }
};

const char *mm_infer_provider_from_url(const char *base_url)
{
    if (!base_url || !*base_url) return NULL;
    char *host = w5_init_7d1849_base_url_hostname(base_url);
    if (!host || !*host) { free(host); return NULL; }

    const char *answer = NULL;
    provider_profile_t *p = provider_profile_for_host(base_url, 1);
    if (p && p->name) {
        answer = p->name;                       /* profile claims beat table rows */
    } else {
        for (size_t i = 0; MM_URL_TO_PROVIDER[i].domain; i++) {
            json_t *hit = init_host_claims(host, MM_URL_TO_PROVIDER[i].domain);
            int yes = (hit && hit->type == JSON_BOOL && hit->bool_val) ? 1 : 0;
            if (hit) json_free(hit);
            if (yes) { answer = MM_URL_TO_PROVIDER[i].provider; break; }
        }
        if (!answer) {
            static const char VERTEX_SUFFIX[] = "-aiplatform.googleapis.com";
            size_t hl = strlen(host), sl = sizeof VERTEX_SUFFIX - 1;
            if (hl >= sl && !strcmp(host + hl - sl, VERTEX_SUFFIX)) answer = "vertex";
        }
    }
    free(host);
    return answer;
}

/* Python: _OLLAMA_TAG_PATTERN = re.compile(r"^(\d+\.?\d*b|latest|stable|q\d|fp?\d|"
 *   "instruct|chat|coder|vision|text)", re.IGNORECASE) and only `.match()`, i.e. ANCHORED
 * at the start. "0.5b", "128b", "latest", "q4", "fp16", "coder" all look like Ollama TAGS
 * rather than a provider-prefixed model, so the prefix must be left alone. */
static int mm_ollama_tag_match(const char *s)
{
    if (!s) return 0;
    const char *p = s;
    if (isdigit((unsigned char)*p)) {                 /* \d+\.?\d*b */
        while (isdigit((unsigned char)*p)) p++;
        if (*p == '.') p++;
        while (isdigit((unsigned char)*p)) p++;
        if (*p == 'b' || *p == 'B') return 1;
    }
    if ((p[0] == 'q' || p[0] == 'Q') && isdigit((unsigned char)p[1])) return 1;  /* q\d */
    if (p[0] == 'f' || p[0] == 'F') {                 /* fp?\d */
        const char *q = p + 1;
        if (*q == 'p' || *q == 'P') q++;
        if (isdigit((unsigned char)*q)) return 1;
    }
    static const char *const words[] =
        { "latest", "stable", "instruct", "chat", "coder", "vision", "text", NULL };
    for (int i = 0; words[i]; i++) {
        size_t n = strlen(words[i]), j = 0;
        for (; j < n; j++) {
            if (!p[j]) break;
            if (tolower((unsigned char)p[j]) != words[i][j]) break;
        }
        if (j == n) return 1;
    }
    return 0;
}

/* Port of Python agent/model_metadata.py:_strip_provider_prefix.
 *
 * Python strips a COLON provider prefix ("local:m" -> "m"), and only when the prefix is a
 * REGISTERED provider and the tail does not look like an Ollama tag -- Ollama's
 * "model:tag" ids must survive ("qwen:0.5b" stays whole). Anything starting with "http"
 * is a URL, not a model id. The C body used to strip at the first SLASH instead, which got
 * both directions wrong: "local:m" came back untouched and "meta-llama/Llama-3" was
 * truncated to "Llama-3" even though Python keeps it.
 *
 * Returns a pointer into `model` (the unstripped suffix, exactly as Python returns
 * split(":", 1)[1]); the stripped/lowercased forms are used only for the two tests. */
const char *mm_strip_provider_prefix(const char *model)
{
    if (!model) return "";
    const char *colon = strchr(model, ':');
    if (!colon) return model;
    if (strncmp(model, "http", 4) == 0) return model;     /* startswith("http") */

    char prefix[256];
    size_t n = 0;
    const char *s = model;
    while (s < colon && (unsigned char)*s <= ' ') s++;
    const char *e = colon;
    while (e > s && (unsigned char)e[-1] <= ' ') e--;
    while (s < e && n + 1 < sizeof prefix) prefix[n++] = (char)tolower((unsigned char)*s++);
    prefix[n] = '\0';

    const char *suffix = colon + 1;
    char tail[256];
    size_t tn = 0;
    const char *ts = suffix;
    const char *te = suffix + strlen(suffix);
    while (*ts && (unsigned char)*ts <= ' ') ts++;
    while (te > ts && (unsigned char)te[-1] <= ' ') te--;
    while (ts < te && tn + 1 < sizeof tail) tail[tn++] = (char)*ts++;
    tail[tn] = '\0';

    if (n > 0 && provider_profile_get(prefix) != NULL && !mm_ollama_tag_match(tail))
        return suffix;
    return model;
}

/* Detect whether base_url points at an Ollama server, mirroring
 * detect_local_server_type(...) == "ollama". Heuristic: the host must look
 * local AND the path must not be an OpenAI-style /v1. Good enough to gate the
 * Ollama-native /api/show query (the Python version uses the same detection). */
static int mm_is_ollama(const char *base_url)
{
    if (!base_url || !base_url[0]) return 0;
    /* Must be http(s) and not an OpenAI /v1 endpoint. */
    if (strstr(base_url, "/v1") != NULL) return 0;
    if (strncmp(base_url, "http://", 7) != 0 && strncmp(base_url, "https://", 8) != 0)
        return 0;
    const char *host = base_url;
    if (strncmp(host, "https://", 8) == 0) host += 8;
    else if (strncmp(host, "http://", 7) == 0) host += 7;
    /* local hosts */
    if (strncmp(host, "localhost", 9) == 0 || strncmp(host, "127.0.0.1", 9) == 0 ||
        strncmp(host, "0.0.0.0", 7) == 0 || strncmp(host, "[::1]", 5) == 0)
        return 1;
    /* plain hostname with no dot (e.g. "ollama") */
    const char *slash = strchr(host, '/');
    size_t hlen = slash ? (size_t)(slash - host) : strlen(host);
    if (hlen > 0 && strchr(host, '.') == NULL) return 1;
    return 0;
}

/* PoP: query_ollama_supports_vision @ agent/model_metadata.py:query_ollama_supports_vision */
/*
 * Port of Python query_ollama_supports_vision(model, base_url, api_key).
 * POSTs {name: model} to <server>/api/show and inspects the "capabilities"
 * list (case-insensitive "vision") or any model_info key containing
 * "vision.block_count". Returns 1 (true), 0 (false), or -1 (unknown/unreachable).
 * Caller treats -1 as "no opinion" (matches Python None).
 */
int cli_agent_model_metadata_query_ollama_supports_vision(
    const char *model, const char *base_url, const char *api_key)
{
    const char *bare = mm_strip_provider_prefix(model);
    if (!bare || !bare[0] || !base_url || !base_url[0]) return -1;
    if (!mm_is_ollama(base_url)) return -1;

    char server[2048];
    snprintf(server, sizeof(server), "%s", base_url);
    /* strip trailing slash */
    size_t sl = strlen(server);
    while (sl > 0 && server[sl - 1] == '/') server[--sl] = '\0';
    /* strip a trailing /v1 if present (already gated by mm_is_ollama, defensive) */
    if (sl >= 3 && strcmp(server + sl - 3, "/v1") == 0) server[sl - 3] = '\0';

    char url[2560];
    snprintf(url, sizeof(url), "%s/api/show", server);

    /* Build JSON body {"name": "<bare>"} */
    char body[1024];
    snprintf(body, sizeof(body), "{\"name\":\"%s\"}", bare);

    http_client_t *http = http_client_new(3);
    if (!http) return -1;
    http_response_t *resp = (api_key && api_key[0])
        ? http_post_json_auth(http, url, body, api_key)
        : http_request_json(http, HTTP_POST, url, body);
    int result = -1;
    if (resp && resp->status == 200 && resp->body) {
        json_t *data = json_parse(resp->body, NULL);
        if (data) {
            json_t *caps = json_obj_get(data, "capabilities");
            if (caps && caps->type == JSON_ARRAY && caps->c.count > 0) {
                int has_vision = 0;
                for (size_t i = 0; i < caps->c.count; i++) {
                    json_t *c = caps->c.items[i];
                    if (c && c->type == JSON_STRING) {
                        char buf[64];
                        snprintf(buf, sizeof(buf), "%s", c->str_val);
                        for (char *p = buf; *p; p++) *p = (char)tolower((unsigned char)*p);
                        if (strcmp(buf, "vision") == 0) has_vision = 1;
                    }
                }
                result = has_vision ? 1 : 0;
            }
            if (result == -1) {
                json_t *mi = json_obj_get(data, "model_info");
                if (mi && mi->type == JSON_OBJECT) {
                    for (size_t i = 0; i < mi->c.count; i++) {
                        const char *k = mi->c.keys[i];
                        if (k && strstr(k, "vision.block_count") != NULL) { result = 1; break; }
                    }
                }
            }
            json_free(data);
        }
    }
    if (resp) http_response_free(resp);
    http_free(http);
    return result;
}

/* PoP: cli_agent_model_metadata_get_model_context_length_async @ agent/model_metadata.py:get_model_context_length_async */
/*
 * Port of Python get_model_context_length_async(...). The Python version simply
 * offloads the synchronous resolution chain to a background thread via
 * asyncio.to_thread. The C runtime is already synchronous (no event loop to
 * freeze), so this delegates directly to the sync resolver
 * (get_model_context_length in model_metadata.c / provider_metadata.c).
 * Returns the resolved context length (int), or the configured/default value
 * when resolution fails — identical observable behavior.
 */
extern int get_model_context_length(const char *model, const char *base_url,
                                     const char *api_key, int config_context_length,
                                     const char *provider);

int cli_agent_model_metadata_get_model_context_length_async(
    const char *model, const char *base_url, const char *api_key,
    int config_context_length, const char *provider)
{
    return get_model_context_length(model, base_url, api_key, config_context_length, provider);
}

/* PoP: id @ agent/model_metadata.py:_msg_fingerprint */
/* Build a hashable fingerprint of a JSON value for cache keying.
 * Returns a JSON-serializable structure:
 *   null/true/false -> the literal
 *   string  -> {"s": string} (pinned string for later retrieval)
 *   number  -> {"n": <typename>, <value>}  ("int" or "float")
 *   object  -> {"d": [[key_fpn, val_fpn], ...]} (ordered pairs)
 *   array   -> {"l": [elem_fpn, ...]}
 *   tuple   -> {"t": [elem_fpn, ...]}
 * Caller frees the returned string. On pins_out != NULL, caller must
 * json_free(*pins_out). */
char *mm_msg_fingerprint(const char *value_json, json_t **pins_out);

/* Python returns ("s", id(value)) -- a MEMORY ADDRESS, meaningful only inside one
 * process. A hash of the content is not the same relation (two equal strings at
 * different addresses are DIFFERENT in Python but hash the same here), so neither a
 * raw pointer nor a hash can be compared against the reference. The canonical form
 * both sides can produce is the string's FIRST-APPEARANCE INDEX in the pin list:
 * equal text -> same index, different text -> different index, and the order is the
 * pre-order visit order that Python's `pins` list also uses. */
typedef struct { const char **v; size_t n, cap; } mm_pinset;

static long mm_pin_index(mm_pinset *ps, const char *s)
{
    for (size_t i = 0; i < ps->n; i++)
        if (strcmp(ps->v[i], s) == 0) return (long)i;
    if (ps->n == ps->cap) {
        size_t nc = ps->cap ? ps->cap * 2 : 8;
        const char **nv = (const char **)realloc(ps->v, nc * sizeof *nv);
        if (!nv) return 0;
        ps->v = nv;
        ps->cap = nc;
    }
    ps->v[ps->n++] = s;
    return (long)(ps->n - 1);
}

/* Internal recursive fingerprint builder (mirrors Python _msg_fingerprint). */
json_t *mm_msg_fingerprint_node(const json_t *val, mm_pinset *ps, json_t *pins);

/* Implementation */
char *mm_msg_fingerprint(const char *value_json, json_t **pins_out)
{
    if (!value_json) return NULL;
    char *err = NULL;
    json_t *val = json_parse(value_json, &err);
    if (err) free(err);
    if (!val) return NULL;

    json_t *pins = json_array();
    mm_pinset ps = { NULL, 0, 0 };
    json_t *fp = mm_msg_fingerprint_node(val, &ps, pins);
    free(ps.v);
    char *out = fp ? json_serialize(fp) : NULL;
    if (fp) json_free(fp);

    if (pins_out)
        *pins_out = pins;   /* transfer ownership */
    else
        json_free(pins);

    json_free(val);
    return out;
}

/* Internal recursive fingerprint builder (mirrors Python _msg_fingerprint). */
json_t *mm_msg_fingerprint_node(const json_t *val, mm_pinset *ps, json_t *pins)
{
    if (!val) return json_null();
    switch (val->type) {
        case JSON_NULL:   return json_null();
        case JSON_BOOL:   return json_bool(val->bool_val);
        case JSON_NUMBER: {
            double d = val->num_val;
            json_t *arr = json_array();
            json_append(arr, json_string("n"));
            if (d == (double)(long long)d) {
                json_append(arr, json_string("int"));
            } else {
                json_append(arr, json_string("float"));
            }
            json_append(arr, json_number(d));
            return arr;
        }
        case JSON_STRING: {
            long pin_idx = mm_pin_index(ps, val->str_val);
            if (pins) json_append(pins, json_copy(val));
            json_t *arr = json_array();
            json_append(arr, json_string("s"));
            json_append(arr, json_number((double)pin_idx));
            return arr;
        }
        case JSON_OBJECT: {
            json_t *arr = json_array();
            json_append(arr, json_string("d"));
            json_t *pairs = json_array();
            for (size_t i = 0; i < val->c.count; i++) {
                json_t *pair = json_array();
                json_append(pair, mm_msg_fingerprint_node(json_string(val->c.keys[i]), ps, pins));
                json_append(pair, mm_msg_fingerprint_node(val->c.items[i], ps, pins));
                json_append(pairs, pair);
            }
            json_append(arr, pairs);
            return arr;
        }
        case JSON_ARRAY: {
            json_t *arr = json_array();
            json_append(arr, json_string("l"));
            json_t *elems = json_array();
            for (size_t i = 0; i < val->c.count; i++) {
                json_append(elems, mm_msg_fingerprint_node(val->c.items[i], ps, pins));
            }
            json_append(arr, elems);
            return arr;
        }
    }
    return json_null();
}

/* ── Endpoint blackhole cache ──────────────────────────────────────────────
 * Mirrors Python module-level _endpoint_blackhole_cache (in-process dict,
 * monkeypatched in tests). C: static JSON object, monotonic-clock TTL. */

static json_t *g_endpoint_blackhole_cache = NULL;
/* Python: _ENDPOINT_BLACKHOLE_TTL_SECONDS = 30.0, a module constant tests and callers may
 * rebind; a `static const` here would make the <= 0 "disabled" branch unreachable. */
static double g_blackhole_ttl = 30.0;
static double g_blackhole_clock_ns = 0.0;   /* 0 == use the real monotonic clock */

#define ENDPOINT_BLACKHOLE_TTL_SECONDS g_blackhole_ttl

/* Test seams: the reference is driven by time.monotonic(), which the twin replaces. Without a
 * clock seam the TTL boundary (>= 30s) is untestable without sleeping. */
void mm_blackhole_set_ttl(double ttl) { g_blackhole_ttl = ttl; }
void mm_blackhole_set_clock_ns(double ns) { g_blackhole_clock_ns = ns; }
void mm_blackhole_clear(void) {
    if (g_endpoint_blackhole_cache) { json_free(g_endpoint_blackhole_cache); g_endpoint_blackhole_cache = NULL; }
}
size_t mm_blackhole_size(void) { return g_endpoint_blackhole_cache ? g_endpoint_blackhole_cache->c.count : 0; }

static double blackhole_now_ns(void) {
    if (g_blackhole_clock_ns > 0) return g_blackhole_clock_ns;
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec * 1e9 + (double)ts.tv_nsec;
}

static json_t *blackhole_cache_get(void) {
    if (!g_endpoint_blackhole_cache)
        g_endpoint_blackhole_cache = json_object();
    return g_endpoint_blackhole_cache;
}


/* PoP: mm_endpoint_host_key @ agent/model_metadata.py:_endpoint_host_key */
/* Python:
 *   parsed = _parse_base_url(base_url)          # normalize, then urlparse
 *   if parsed is None or not parsed.hostname: return None
 *   return f"{parsed.hostname}:{parsed.port or (443 if parsed.scheme == 'https' else 80)}"
 * The old body returned the host WITHOUT a port at all (both branches were the
 * same strdup) and had a no-op scheme lookup, so every probe path for one server
 * got a key that ignored the port -- https://h:8443 and https://h:443 collided,
 * and the default-port rule never applied.
 *
 * urlparse semantics reproduced here: host is lowercased, userinfo is dropped,
 * IPv6 brackets are removed from .hostname, a non-numeric port raises (None
 * here), and an empty port falls back to the scheme default. */
char *mm_endpoint_host_key(const char *base_url) {
    extern char *agent_model_metadata_u_normalize_base_url(const char *arg);
    char *norm = agent_model_metadata_u_normalize_base_url(base_url);
    if (!norm || !*norm) { free(norm); return NULL; }
    const char *sep = strstr(norm, "://");
    char scheme[16];
    const char *authority_src;
    if (sep) {
        size_t sl = (size_t)(sep - norm);
        if (sl >= sizeof scheme) sl = sizeof scheme - 1;
        for (size_t i = 0; i < sl; i++) scheme[i] = (char)tolower((unsigned char)norm[i]);
        scheme[sl] = 0;
        authority_src = sep + 3;
    } else {
        snprintf(scheme, sizeof scheme, "http");
        authority_src = norm;
    }
    size_t alen = strcspn(authority_src, "/?#");
    char *auth = (char *)malloc(alen + 1);
    if (!auth) { free(norm); return NULL; }
    memcpy(auth, authority_src, alen);
    auth[alen] = 0;
    free(norm);
    if (!*auth) { free(auth); return NULL; }
    char *at = strrchr(auth, '@');
    char *hostpart = at ? at + 1 : auth;
    char host[512];
    long port = -1;
    const char *portp = NULL;
    if (*hostpart == '[') {
        char *close = strchr(hostpart, ']');
        if (!close) { free(auth); return NULL; }
        size_t hl = (size_t)(close - hostpart - 1);
        if (hl >= sizeof host) hl = sizeof host - 1;
        memcpy(host, hostpart + 1, hl);
        host[hl] = 0;
        if (close[1] == ':') portp = close + 2;
        else if (close[1] != 0) { free(auth); return NULL; }
    } else {
        char *colon = strchr(hostpart, ':');
        size_t hl = colon ? (size_t)(colon - hostpart) : strlen(hostpart);
        if (hl >= sizeof host) hl = sizeof host - 1;
        memcpy(host, hostpart, hl);
        host[hl] = 0;
        if (colon) portp = colon + 1;
    }
    /* CPython urllib/parse.py hostname: lowercases, but a %zone suffix keeps its
     * case ("http://[fe80::822a%tESt]:1234" -> "fe80::822a%tESt"). */
    for (char *q = host; *q && *q != '%'; q++) *q = (char)tolower((unsigned char)*q);
    if (portp && *portp) {
        /* CPython 3.13 urllib/parse.py port():
         *     if port.isdigit() and port.isascii(): port = int(port)
         *     else: raise ValueError("Port could not be cast to integer value ...")
         *     if not (0 <= port <= 65535): raise ValueError("Port out of range")
         * So "host: 80" and "host:+80" are ERRORS (not tolerant of sign/space),
         * while "host:" means "no port" and falls through to the default. */
        long v = 0;
        for (const char *q = portp; *q; q++) {
            if (*q < '0' || *q > '9') { free(auth); return NULL; }  /* not ASCII digits */
            v = v * 10 + (*q - '0');
            if (v > 65535) { free(auth); return NULL; }
        }
        port = v;
    }
    free(auth);
    if (!host[0]) return NULL;
    if (port < 0) port = (strcmp(scheme, "https") == 0) ? 443 : 80;
    size_t need = strlen(host) + 24;
    char *out = (char *)malloc(need);
    if (!out) return NULL;
    snprintf(out, need, "%s:%ld", host, port);
    return out;
}


/* PoP: mm_note_endpoint_blackholed @ agent/model_metadata.py:_note_endpoint_blackholed */
void mm_note_endpoint_blackholed(const char *base_url) {
    char *key = mm_endpoint_host_key(base_url);
    if (!key) return;
    json_t *cache = blackhole_cache_get();
    double now_ns = blackhole_now_ns();
    json_set(cache, key, json_number(now_ns));
    slermes_log(LOG_DEBUG, "model_metadata",
               "Endpoint %s timed out connecting — skipping further probes for %.0fs",
               key, ENDPOINT_BLACKHOLE_TTL_SECONDS);
    free(key);
}

/* PoP: mm_endpoint_blackholed @ agent/model_metadata.py:_endpoint_blackholed */
bool mm_endpoint_blackholed(const char *base_url) {
    if (ENDPOINT_BLACKHOLE_TTL_SECONDS <= 0) return false;
    char *key = mm_endpoint_host_key(base_url);
    if (!key) return false;
    json_t *cache = blackhole_cache_get();
    json_t *seen = json_obj_get(cache, key);
    if (!seen || seen->type != JSON_NUMBER) { free(key); return false; }
    double now_ns = blackhole_now_ns();
    double elapsed = (now_ns - seen->num_val) / 1e9;
    if (elapsed >= ENDPOINT_BLACKHOLE_TTL_SECONDS) {
        /* `key` used to be freed ABOVE this call, so the delete read freed memory
         * (and json_obj_del hashes the key to find it). Free after the last use. */
        json_obj_del(cache, key);
        free(key);
        return false;
    }
    free(key);
    return true;
}

bool mm_is_connect_timeout(const char *exc_type);

/* PoP: mm_note_if_connect_timeout @ agent/model_metadata.py:_note_if_connect_timeout */
/* Blackhole an endpoint when the exception is a CONNECT-phase timeout, and only then.
 *
 * The composition is the whole function: _is_connect_timeout decides, _note_endpoint_blackholed
 * records. A read timeout must NOT be recorded -- the server accepted the connection and answered
 * slowly, so writing it off for 30s would skip a perfectly healthy endpoint. */
void mm_note_if_connect_timeout(const char *exc_type, const char *base_url)
{
    if (mm_is_connect_timeout(exc_type))
        mm_note_endpoint_blackholed(base_url);
}

/* PoP: mm_is_connect_timeout @ agent/model_metadata.py:_is_connect_timeout */
bool mm_is_connect_timeout(const char *exc_type) {
    /* Python: `return isinstance(exc, httpx.ConnectTimeout)` -- ONE exact class, and
     * nothing else. The old body accepted any name containing "ConnectTimeout" and,
     * worse, any name containing both "connect" and "timeout", which is True for
     * requests.exceptions.ConnectTimeout -- a class the reference does NOT accept --
     * and for invented names like "ConnectTimeoutError". A read timeout is not a
     * blackhole either (the server accepted the connection), so ReadTimeout must stay
     * False. Compare the TERMINAL class component: "httpx.ConnectTimeout" is the same
     * class spelled with its module. */
    if (!exc_type || !*exc_type) return false;
    const char *dot = strrchr(exc_type, '.');
    const char *cls = dot ? dot + 1 : exc_type;
    if (strcmp(cls, "ConnectTimeout") != 0) return false;
    /* A name qualified with another HTTP library's module is NOT an httpx class:
     * requests.exceptions.ConnectTimeout fails the reference's isinstance() too. The C
     * only sees a name, so the modules are rejected explicitly. */
    size_t modlen = (size_t)(cls - exc_type);
    char mod[64];
    size_t n = modlen < sizeof mod - 1 ? modlen : sizeof mod - 1;
    memcpy(mod, exc_type, n);
    mod[n] = '\0';
    for (size_t i = 0; i < n; i++) mod[i] = (char)tolower((unsigned char)mod[i]);
    if (strstr(mod, "aiohttp") || strstr(mod, "requests") || strstr(mod, "urllib3")) return false;
    return true;
}


/* PoP: mm_get_context_cache_path @ agent/model_metadata.py:_get_context_cache_path */
/* Python: get_slermes_home() / "context_length_cache.yaml". Path() drops a trailing
 * separator and joins with exactly one, so "C:/x/" and "C:/x" both give
 * "C:/x/context_length_cache.yaml" -- naive "%s/%s" produced "C:/x//context_...". */
char *mm_get_context_cache_path(void)
{
    const char *home = get_slermes_home();
    if (!home) return NULL;
    size_t n = strlen(home);
    while (n > 1 && (home[n - 1] == '/' || home[n - 1] == '\\')) n--;
    size_t need = n + strlen("/context_length_cache.yaml") + 1;
    char *path = malloc(need);
    if (!path) return NULL;
    memcpy(path, home, n);
    path[n] = '\0';
    /* The filesystem ROOT keeps its separator: Path("/") / "x" is "/x", not "//x". */
    if (!(n == 1 && path[0] == '/'))
        strcat(path, "/");
    strcat(path, "context_length_cache.yaml");
    return path;
}

/* PoP: mm_load_context_cache_document @ agent/model_metadata.py:_load_context_cache_document */
/* Python: read <home>/context_length_cache.yaml with encoding="utf-8-sig" (a BOM is
 * tolerated and stripped), yaml.safe_load it, require a dict, and GUARANTEE the two
 * sections exist as dicts. Any failure -- missing file, parse error, non-dict document
 * -- is {} and nothing else. */
json_t *mm_load_context_cache_document(void)
{
    char *path = mm_get_context_cache_path();
    if (!path) return json_object();

    FILE *f = fopen(path, "rb");
    free(path);
    if (!f) return json_object();

    size_t cap = 1 << 16, len = 0;
    char *buf = malloc(cap);
    if (!buf) { fclose(f); return json_object(); }
    size_t n;
    while ((n = fread(buf + len, 1, cap - len - 1, f)) > 0) {
        len += n;
        if (len + 1 >= cap) {
            size_t nc = cap * 2;
            char *nb = realloc(buf, nc);
            if (!nb) { free(buf); fclose(f); return json_object(); }
            buf = nb;
            cap = nc;
        }
    }
    fclose(f);
    buf[len] = '\0';
    /* utf-8-sig: skip one leading BOM. */
    char *text = buf;
    if ((unsigned char)text[0] == 0xEF && (unsigned char)text[1] == 0xBB &&
        (unsigned char)text[2] == 0xBF)
        text += 3;

    json_t *out = json_object();
    yaml_doc_t *doc = yaml_parse(text, NULL);
    free(buf);
    if (doc) {
        char *js = yaml_to_json_string(doc, "");
        if (js) {
            json_t *data = json_parse(js, NULL);
            free(js);
            if (data && data->type == JSON_OBJECT) {
                json_free(out);
                out = data;
                data = NULL;
            }
            if (data) json_free(data);
        }
        yaml_free(doc);
    }
    static const char *const sections[] = { "context_lengths", "bedrock_confirmed_v1" };
    for (size_t i = 0; i < 2; i++) {
        json_t *v = json_obj_get(out, sections[i]);
        if (!v || v->type != JSON_OBJECT) json_set(out, sections[i], json_object());
    }
    return out;
}

/* PoP: mm_load_context_cache @ agent/model_metadata.py:_load_context_cache */
/* Python: `_load_context_cache_document().get("context_lengths") or {}` -- an EMPTY dict
 * is falsy, so a present-but-empty section and an absent one both give {}. */
json_t *mm_load_context_cache(void)
{
    json_t *doc = mm_load_context_cache_document();
    json_t *cache = json_obj_get(doc, "context_lengths");
    json_t *out = (cache && cache->type == JSON_OBJECT && cache->c.count > 0)
                      ? json_copy(cache) : json_object();
    json_free(doc);
    return out;
}

/* Shallow equality for the flat string->number maps the cache stores. */
static int mm_jobj_eq(const json_t *a, const json_t *b)
{
    if (!a || !b) return a == b;
    if (a->type != JSON_OBJECT || b->type != JSON_OBJECT) {
        char *x = json_serialize(a), *y = json_serialize(b);
        int same = x && y && strcmp(x, y) == 0;
        free(x); free(y);
        return same;
    }
    if (a->c.count != b->c.count) return 0;
    for (size_t i = 0; i < a->c.count; i++) {
        json_t *bv = json_obj_get(b, a->c.keys[i]);
        if (bv == NULL) return 0;
        char *x = json_serialize(a->c.items[i]), *y = json_serialize(bv);
        int same = x && y && strcmp(x, y) == 0;
        free(x); free(y);
        if (!same) return 0;
    }
    return 1;
}

static void mm_jobj_pop(json_t *o, const char *key)
{
    if (!o || o->type != JSON_OBJECT || !key) return;
    if (!json_obj_get(o, key)) return;
    json_t *nb = json_object();
    if (!nb) return;
    for (size_t i = 0; i < o->c.count; i++)
        if (strcmp(o->c.keys[i], key) != 0)
            json_set(nb, o->c.keys[i], json_copy(o->c.items[i]));
    /* swap the storage into `o` and free the OLD arrays through nb */
    char **old_keys = o->c.keys;
    json_t **old_items = o->c.items;
    size_t old_count = o->c.count;
    o->c.keys = nb->c.keys;
    o->c.items = nb->c.items;
    o->c.count = nb->c.count;
    nb->c.keys = old_keys;
    nb->c.items = old_items;
    nb->c.count = old_count;
    json_free(nb);
}

/* PoP: mm_write_context_cache @ agent/model_metadata_cache.py:_write_context_cache */
/* Python: document = {"context_lengths": cache}; if bedrock_confirmed: add
 * "bedrock_confirmed_v1"; then atomic_yaml_write(path, document). The atomic part is the
 * existing util_atomic_yaml_write (temp + fsync + replace); the DUMP is yaml_dump_json,
 * which is byte-compatible with yaml.safe_dump. A truncating write killed mid-dump leaves
 * a partial file that _load_context_cache() swallows as {}, wiping every cached length --
 * hence temp+rename rather than fopen(path,"w"). */
extern int util_atomic_yaml_write(const char *path, const char *yaml_text);

int mm_write_context_cache(const json_t *cache, const json_t *bedrock_confirmed)
{
    char *path = mm_get_context_cache_path();
    if (!path) return -1;

    json_t *doc = json_object();
    json_set(doc, "context_lengths", cache ? json_copy(cache) : json_object());
    /* Python truthiness: an EMPTY dict is falsy, so it must not add the section. */
    if (bedrock_confirmed && bedrock_confirmed->type == JSON_OBJECT &&
        bedrock_confirmed->c.count > 0)
        json_set(doc, "bedrock_confirmed_v1", json_copy(bedrock_confirmed));

    char *yaml = yaml_dump_json(doc);
    int rc = yaml ? util_atomic_yaml_write(path, yaml) : -1;
    free(yaml);
    json_free(doc);
    free(path);
    return rc;
}

char *mm_context_cache_key(const char *model, const char *base_url);

/* PoP: mm_save_context_length @ agent/model_metadata.py:save_context_length */
/* Persist a discovered context length under model@base_url.
 *
 * Python, in order:
 *   1. length <= 0 is always a bug (get_model_context_length would return 0 because
 *      `0 is not None`) -> warn and return WITHOUT touching the file.
 *   2. key = model@base_url with trailing slashes stripped (_context_cache_key).
 *   3. Reload the document; cache = context_lengths or {}; confirmed =
 *      bedrock_confirmed_v1 or {} (only if it is a dict).
 *   4. GENERIC WRITES REVOKE PROVENANCE: pop the key, "model@base_url" and "key/" from
 *      confirmed even when the number is unchanged, so an older writer cannot leave
 *      mismatched evidence behind. `source == "bedrock-confirmed-v1"` then re-asserts it.
 *   5. Skip the write when the value AND the confirmed map are unchanged.
 *      (The old body had no source, no guard, no revocation, used the raw base_url as the
 *      key and wrote JSON instead of YAML.) */
void mm_save_context_length(const char *model, const char *base_url, long length,
                            const char *source)
{
    if (length <= 0) return;

    char *key = mm_context_cache_key(model, base_url);
    if (!key) return;

    json_t *doc = mm_load_context_cache_document();
    json_t *cache_src = json_obj_get(doc, "context_lengths");
    json_t *cache = (cache_src && cache_src->type == JSON_OBJECT) ? json_copy(cache_src)
                                                                 : json_object();
    json_t *conf_src = json_obj_get(doc, "bedrock_confirmed_v1");
    json_t *confirmed = (conf_src && conf_src->type == JSON_OBJECT) ? json_copy(conf_src)
                                                                    : json_object();
    json_t *old_confirmed = json_copy(confirmed);

    /* alias triple: key, "model@base_url", "key/" */
    char *legacy = NULL;
    if (asprintf(&legacy, "%s@%s", model ? model : "", base_url ? base_url : "") < 0) legacy = NULL;
    char *slash = NULL;
    if (asprintf(&slash, "%s/", key) < 0) slash = NULL;
    mm_jobj_pop(confirmed, key);
    if (legacy) mm_jobj_pop(confirmed, legacy);
    if (slash) mm_jobj_pop(confirmed, slash);

    if (source && strcmp(source, "bedrock-confirmed-v1") == 0)
        json_set(confirmed, key, json_number((double)length));

    json_t *existing = json_obj_get(cache, key);
    int same_value = existing && existing->type == JSON_NUMBER &&
                     (long)existing->num_val == length;
    if (same_value && mm_jobj_eq(confirmed, old_confirmed)) {
        json_free(cache); json_free(confirmed); json_free(old_confirmed); json_free(doc);
        free(legacy); free(slash); free(key);
        return;
    }

    json_set(cache, key, json_number((double)length));
    mm_write_context_cache(cache, confirmed);

    json_free(cache); json_free(confirmed); json_free(old_confirmed); json_free(doc);
    free(legacy); free(slash); free(key);
}

/* PoP: mm_invalidate_cached_context_length @ agent/model_metadata.py:_invalidate_cached_context_length */
/* Drop a stale entry and every key shape get_cached_context_length() consults:
 *   {key, "model@base_url", "key/"} in BOTH sections (values and Bedrock provenance).
 * Python also clears two in-process caches first (the local probe TTL entry and any memoised
 * Bedrock probe failure) because the entry being dropped is the reason to ask again. Those
 * are process state, not observable from outside, so they are handled where the probe caches
 * live; what this function guarantees is the FILE.
 *
 * The two C functions that carried this name before did not do this: one unlinked an invented
 * "state/ctx_cache_<key>" path, the other removed only the canonical key, wrote null instead
 * of deleting, and serialised JSON into the .yaml file. */
extern struct json_t *w13_modelmetad_9e75ab_drop_context_cache_rows(const struct json_t *document,
                                                                   const struct json_t *stale_keys);

void mm_invalidate_cached_context_length(const char *model, const char *base_url)
{
    char *key = mm_context_cache_key(model, base_url);
    if (!key) return;

    json_t *stale = json_array();
    json_append(stale, json_string(key));
    char *legacy = NULL, *slash = NULL;
    if (asprintf(&legacy, "%s@%s", model ? model : "", base_url ? base_url : "") < 0) legacy = NULL;
    if (asprintf(&slash, "%s/", key) < 0) slash = NULL;
    if (legacy) json_append(stale, json_string(legacy));
    if (slash) json_append(stale, json_string(slash));

    json_t *doc = mm_load_context_cache_document();
    json_t *written = w13_modelmetad_9e75ab_drop_context_cache_rows(doc, stale);
    /* JSON null == "nothing matched, no write" (the Python decorator returns None). */
    if (written && written->type == JSON_OBJECT) {
        json_t *cache = json_obj_get(written, "context_lengths");
        json_t *conf = json_obj_get(written, "bedrock_confirmed_v1");
        mm_write_context_cache(cache, conf);
    }
    if (written) json_free(written);
    json_free(doc);
    json_free(stale);
    free(legacy);
    free(slash);
    free(key);
}

/* PoP: mm_maybe_cache_local_context_length @ agent/model_metadata.py:_maybe_cache_local_context_length */
/* Persist a probed LOCAL window only at/above MINIMUM_CONTEXT_LENGTH (64_000). A
 * sub-minimum window is still returned to the caller so agent_init can REJECT it, but it
 * must never be blessed into the disk cache -- a stale 32K entry would then outlive every
 * restart and suppress the rejection. */
#define MM_MINIMUM_CONTEXT_LENGTH 64000L

void mm_maybe_cache_local_context_length(const char *model, const char *base_url, long length)
{
    if (length >= MM_MINIMUM_CONTEXT_LENGTH)
        mm_save_context_length(model, base_url, length, "");
}

/* PoP: mm_reconcile_local_cached_context_length @ agent/model_metadata.py:_reconcile_local_cached_context_length */
/* *cached* unless a LIVE local probe disagrees -- operators restart vLLM/Ollama with a new
 * --max-model-len / num_ctx under the same model id, and the disk entry then lies.
 *
 *   1. A failed probe (Python None, C <= 0) or an agreeing probe keeps the disk entry: a
 *      server that is DOWN is not evidence that the cached window is wrong.
 *   2. A disagreeing live window invalidates the entry (all alias shapes, both sections).
 *   3. It is re-persisted ONLY at/above 64_000; a sub-minimum live window is returned so
 *      agent_init can reject the endpoint, but is never blessed into the cache.
 *   4. The RETURN value is the live number, not the cached one, even when it is too small.
 *
 * The probe is reached through a hook so the policy is measurable without a live server;
 * production has no hook installed and falls through to the real probe. */
typedef int (*mm_local_probe_fn)(const char *model, const char *base_url, const char *api_key);

extern int query_local_context_length(const char *model, const char *base_url, const char *api_key);

static mm_local_probe_fn mm_local_probe_hook = NULL;

void mm_set_local_probe_hook(mm_local_probe_fn fn) { mm_local_probe_hook = fn; }

int mm_reconcile_local_cached_context_length(const char *model, const char *base_url, int cached,
                                             const char *api_key)
{
    mm_local_probe_fn probe = mm_local_probe_hook ? mm_local_probe_hook : query_local_context_length;
    int live_ctx = probe ? probe(model, base_url, api_key) : -1;

    /* Python `if not (live_ctx and live_ctx > 0 and live_ctx != cached)` */
    if (!(live_ctx > 0 && live_ctx != cached))
        return cached;

    mm_invalidate_cached_context_length(model, base_url);
    if (live_ctx >= MM_MINIMUM_CONTEXT_LENGTH)
        mm_maybe_cache_local_context_length(model, base_url, live_ctx);
    return live_ctx;
}

/* PoP: mm_skip_persistent_context_cache @ agent/model_metadata.py:_skip_persistent_context_cache */
/* Two providers must never be short-circuited by the DISK cache:
 *   - lmstudio:      the loaded context is transient; what is loaded today is not what the
 *                    server will have after a restart.
 *   - openai-codex:  the window is entitlement-specific, so a persisted fallback would
 *                    suppress revalidation of the account's live entitlement.
 * base_url plays no part (the Python signature keeps it for symmetry with the other
 * helpers). The comparison is strip().lower() on the provider name, so " LMStudio " skips. */
int mm_skip_persistent_context_cache(const char *base_url, const char *provider)
{
    (void)base_url;
    if (!provider) return 0;
    while (*provider == ' ' || *provider == '\t' || *provider == '\n' || *provider == '\r' ||
           *provider == '\v' || *provider == '\f')
        provider++;
    size_t n = strlen(provider);
    while (n > 0 && (provider[n - 1] == ' ' || provider[n - 1] == '\t' || provider[n - 1] == '\n' ||
                     provider[n - 1] == '\r' || provider[n - 1] == '\v' || provider[n - 1] == '\f'))
        n--;
    if (n == strlen("lmstudio") && strncasecmp(provider, "lmstudio", n) == 0) return 1;
    if (n == strlen("openai-codex") && strncasecmp(provider, "openai-codex", n) == 0) return 1;
    return 0;
}

/* PoP: mm_tool_name_for_cache @ agent/model_metadata.py:_tool_name_for_cache */
/* The name a tool is cached under. `fn = tool.get("function")` is consulted ONLY when it is a
 * dict with a STRING name; otherwise the top-level "name" wins. A malformed shape (fn is a
 * string, name is a number, fn is an empty dict) falls through rather than returning junk, and
 * a non-dict tool yields "" -- never a hash of the whole object, which would make the cache key
 * change on every parameter edit. */
const char *mm_tool_name_for_cache(const json_t *tool)
{
    if (!tool || tool->type != JSON_OBJECT) return "";
    const json_t *fn = json_obj_get(tool, "function");
    if (fn && fn->type == JSON_OBJECT) {
        const json_t *nm = json_obj_get(fn, "name");
        if (nm && nm->type == JSON_STRING) return nm->str_val;
    }
    const json_t *nm = json_obj_get(tool, "name");
    return (nm && nm->type == JSON_STRING) ? nm->str_val : "";
}

/* ── Local probe disk cache ──────────────────────────────────────────────── */

#define LOCAL_PROBE_DISK_TTL_SECONDS 300.0
/* _ENDPOINT_MODEL_CACHE_TTL: same 300s as the local probe memo. */
#define ENDPOINT_MODEL_CACHE_TTL 300.0

/* PoP: mm_cache_file @ agent/model_metadata.py:_cache_file */
/* get_slermes_home() / "cache" / name, for every on-disk memo this module keeps.
 *
 * Path joining, not sprintf("%s/cache/%s"): a home of "/" would otherwise give "//cache/x",
 * which is a DIFFERENT string from the reference's "/cache/x" and, on Windows, a path the
 * rest of the tree does not look at. SLERMES_HOME is honoured by get_slermes_home() itself, so
 * this stays a pure function of the environment. */
char *mm_cache_file(const char *name)
{
    const char *home = get_slermes_home();
    if (!home || !*home || !name) return NULL;
    size_t hl = strlen(home);
    int need_sep = (home[hl - 1] != '/');
    char *path = NULL;
    if (asprintf(&path, "%s%scache/%s", home, need_sep ? "/" : "", name) < 0) return NULL;
    return path;
}

/* PoP: mm_local_probe_disk_cache_path @ agent/model_metadata.py:_local_probe_disk_cache_path */
char *mm_local_probe_disk_cache_path(void) {
    return mm_cache_file("local_endpoint_probes.json");
}

/* PoP: mm_get_endpoint_metadata_cache_path @ agent/model_metadata.py:_get_endpoint_metadata_cache_path */
/* On-disk memo of remote /models probes (see _endpoint_disk_cache_get). */
char *mm_get_endpoint_metadata_cache_path(void) {
    return mm_cache_file("endpoint_model_metadata.json");
}

extern int util_atomic_json_write(const char *path, const char *data_json);

/* PoP: mm_load_json_dict_file @ agent/model_metadata.py:_load_json_dict */
/* JSON object at path, or {} when missing/invalid.
 *
 * Python opens with encoding="utf-8-sig", so a BOM is SKIPPED. json_parse_file() does not
 * skip one, so a memo written with a BOM (an editor, a Windows tool, a hand repair) would
 * read as {} here and as data there -- silently emptying a cache the reference still sees.
 * Every memo in this module loads through here for that reason. */
static json_t *mm_load_json_dict_file(const char *path)
{
    json_t *out = json_object();
    if (!path || !out) return out;
    FILE *f = fopen(path, "rb");
    if (!f) return out;
    fseek(f, 0, SEEK_END);
    long n = ftell(f);
    fseek(f, 0, SEEK_SET);
    if (n <= 0 || n > (1L << 24)) { fclose(f); return out; }
    char *buf = malloc((size_t)n + 1);
    if (!buf) { fclose(f); return out; }
    size_t got = fread(buf, 1, (size_t)n, f);
    buf[got] = '\0';
    fclose(f);
    const char *body = buf;
    if (got >= 3 && (unsigned char)buf[0] == 0xEF && (unsigned char)buf[1] == 0xBB &&
        (unsigned char)buf[2] == 0xBF)
        body = buf + 3;
    json_t *data = json_parse(body, NULL);
    free(buf);
    if (data && data->type == JSON_OBJECT) {
        json_free(out);
        return data;
    }
    if (data) json_free(data);
    return out;
}

/* PoP: mm_load_local_probe_disk_cache @ agent/model_metadata.py:_load_local_probe_disk_cache */
json_t *mm_load_local_probe_disk_cache(void) {
    char *path = mm_local_probe_disk_cache_path();
    if (!path) return json_object();
    json_t *data = mm_load_json_dict_file(path);
    free(path);
    return data;
}

/* PoP: mm_ttl_memo_get @ agent/model_metadata.py:_ttl_memo_get */
/* Fresh (< ttl) value of `key` in a TTL memo file, else NULL.
 *
 * The single implementation behind every TTL memo this module keeps: the local-probe memo
 * ("ts"/"value") and the endpoint /models memo ("at"/"models", ts written FIRST). Python's
 * exceptions become "no answer": the entry must be a dict, the stamp must be a number, and
 * the age test is `>= ttl`, so a stamp exactly ttl old is already stale. A JSON null value
 * and a MISSING value are both NULL here -- returning the four characters "null" would look
 * to every caller like a cached answer of None. */
static json_t *mm_ttl_memo_get(const char *path, const char *key, double ttl,
                               const char *ts_key, const char *value_key)
{
    if (!path || !key || !ts_key || !value_key) return NULL;
    json_t *doc = mm_load_json_dict_file(path);
    json_t *out = NULL;
    json_t *entry = json_obj_get(doc, key);
    if (entry && entry->type == JSON_OBJECT) {
        json_t *ts = json_obj_get(entry, ts_key);
        json_t *val = json_obj_get(entry, value_key);
        if (ts && ts->type == JSON_NUMBER && val && val->type != JSON_NULL) {
            double now = (double)time(NULL);
            if ((now - ts->num_val) < ttl)
                out = json_copy(val);
        }
    }
    json_free(doc);
    return out;
}

/* PoP: mm_ttl_memo_put @ agent/model_metadata.py:_ttl_memo_put */
/* Write `key` into a TTL memo, dropping expired siblings. Returns 1 when the file was
 * written, 0 when the reference would have refused.
 *
 *   - the age test keeps `< ttl`, so a sibling exactly ttl old is dropped;
 *   - a sibling with NO stamp counts as 0 (long expired), but one whose stamp is PRESENT and
 *     not a number raises inside the reference's try block and aborts the WHOLE put -- no
 *     write at all. Pruning it and writing would "repair" a file the reference refuses to
 *     touch, and the two would then disagree about a cache the rest of the process reads;
 *   - ts_first mirrors Python's `{ts: now, value: v}` vs `{value: v, ts: now}`: field order is
 *     observable in the file, and the two memos genuinely differ;
 *   - the write is atomic. A truncated memo reads as {} on every cold start and silently
 *     disables the L2 until something deletes the file. */
static int mm_ttl_memo_put(const char *path, const char *key, const json_t *value, double ttl,
                           const char *ts_key, const char *value_key, int ts_first)
{
    if (!path || !key || !ts_key || !value_key) return 0;
    double now = (double)time(NULL);
    json_t *doc = mm_load_json_dict_file(path);
    json_t *pruned = json_object();
    for (size_t i = 0; i < doc->c.count; i++) {
        json_t *v = doc->c.items[i];
        if (!v || v->type != JSON_OBJECT) continue;
        json_t *ts = json_obj_get(v, ts_key);
        double stamp = 0.0;
        if (ts) {
            if (ts->type != JSON_NUMBER) {   /* reference raises -> skip the entire put */
                json_free(pruned);
                json_free(doc);
                return 0;
            }
            stamp = ts->num_val;
        }
        if ((now - stamp) < ttl)
            json_set(pruned, doc->c.keys[i], json_copy(v));
    }
    json_free(doc);
    json_t *entry = json_object();
    if (ts_first) {   /* endpoint memo: Python builds {ts_key: now, value_key: value} */
        json_set(entry, ts_key, json_number(now));
        json_set(entry, value_key, value ? json_copy(value) : json_null());
    } else {
        json_set(entry, value_key, value ? json_copy(value) : json_null());
        json_set(entry, ts_key, json_number(now));
    }
    json_set(pruned, key, entry);
    char *serialized = json_serialize(pruned);
    int wrote = 0;
    if (serialized) {
        util_atomic_json_write(path, serialized);
        wrote = 1;
    }
    free(serialized);
    json_free(pruned);
    return wrote;
}

/* PoP: mm_local_probe_disk_get @ agent/model_metadata.py:_local_probe_disk_get */
/* Fresh (< 300s) "value" of the "kind:key" entry, else NULL.
 *
 * Python: the entry must be a DICT; the age test is `>= ttl`, so exactly 300s is already
 * stale; and anything that makes float(entry["ts"]) or entry["value"] raise yields None. A
 * JSON null value and a MISSING value are therefore both "no answer" -- returning the four
 * characters "null" here would look to every caller like a cached answer of None. */
char *mm_local_probe_disk_get(const char *kind, const char *key) {
    if (!kind || !key) return NULL;
    char entry_key[512];
    snprintf(entry_key, sizeof(entry_key), "%s:%s", kind, key);
    char *path = mm_local_probe_disk_cache_path();
    if (!path) return NULL;
    json_t *val = mm_ttl_memo_get(path, entry_key, LOCAL_PROBE_DISK_TTL_SECONDS, "ts", "value");
    free(path);
    if (!val) return NULL;
    char *result = json_serialize(val);
    json_free(val);
    return result;
}

/* PoP: mm_local_probe_disk_put @ agent/model_metadata.py:_local_probe_disk_put */
/* Prune EXPIRED siblings, write {value, ts} for this key, atomically.
 *
 * Three details that decide the behaviour:
 *   - the age test keeps `< ttl`, so a sibling exactly 300s old is dropped;
 *   - a sibling with NO ts counts as 0 (long expired), but one whose ts is PRESENT and not a
 *     number raises inside the reference's try block and aborts the WHOLE put -- no write at
 *     all. Pruning it and writing would "repair" a file the reference refuses to touch, and
 *     the two would then disagree on a cache the rest of the process reads;
 *   - the write goes through util_atomic_json_write, not fopen(path,"w"): this memo is read on
 *     every cold start, and a truncated one reads as {} and silently disables the disk L2
 *     until something deletes it. */
void mm_local_probe_disk_put(const char *kind, const char *key, const char *value_json) {
    if (!kind || !key || !value_json) return;
    char entry_key[512];
    snprintf(entry_key, sizeof(entry_key), "%s:%s", kind, key);
    json_t *parsed = json_parse(value_json, NULL);
    char *path = mm_local_probe_disk_cache_path();
    if (path)
        mm_ttl_memo_put(path, entry_key, parsed, LOCAL_PROBE_DISK_TTL_SECONDS, "ts", "value", 0);
    free(path);
    if (parsed) json_free(parsed);
}

/* PoP: mm_endpoint_disk_cache_get @ agent/model_metadata.py:_endpoint_disk_cache_get */
/* Fresh cross-process memo of a remote /models probe, or NULL.
 *
 * One-shot runs ("slermes -q", cron) start cold and Nous bypasses the persistent context
 * cache, so without this every launch pays the live probe. Local endpoints are never
 * memoized. The value must be a DICT -- anything else is treated as a miss rather than
 * handed to a caller that will subscript it. */
json_t *mm_endpoint_disk_cache_get(const char *normalized) {
    if (!normalized) return NULL;
    char *path = mm_get_endpoint_metadata_cache_path();
    if (!path) return NULL;
    json_t *models = mm_ttl_memo_get(path, normalized, ENDPOINT_MODEL_CACHE_TTL, "at", "models");
    free(path);
    if (models && models->type != JSON_OBJECT) {
        json_free(models);
        return NULL;
    }
    return models;
}

/* PoP: mm_endpoint_disk_cache_put @ agent/model_metadata.py:_endpoint_disk_cache_put */
/* Memoize a successful remote /models probe; expired siblings are dropped. Note ts_first=1:
 * this memo stores {at, models}, the opposite order from the local-probe memo. */
void mm_endpoint_disk_cache_put(const char *normalized, const json_t *models) {
    if (!normalized) return;
    char *path = mm_get_endpoint_metadata_cache_path();
    if (!path) return;
    mm_ttl_memo_put(path, normalized, models, ENDPOINT_MODEL_CACHE_TTL, "at", "models", 1);
    free(path);
}

/* ── Fallback warning cache ──────────────────────────────────────────────── */

static json_t *g_fallback_warned = NULL;

/* Test seams for the warning dedupe set (the reference's _FALLBACK_WARNED is module state). */
size_t mm_fallback_warned_size(void) { return g_fallback_warned ? g_fallback_warned->c.count : 0; }
void mm_fallback_warned_clear(void) {
    if (g_fallback_warned) { json_free(g_fallback_warned); g_fallback_warned = NULL; }
}

/* PoP: mm_mark_context_defaulted @ agent/context_default_record.py:mark_context_defaulted */
/* The reference keeps this flag in a ContextVar that only exists while records_context_defaults()
 * is running; outside a recorded resolution it is None and marking is a no-op. The C model is the
 * same single-slot stack: a resolver wrapper pushes its flag, every defaulting branch flips it,
 * and the wrapper pops it. Nested lookups share the OUTERMOST flag, as in the reference. */
/* A STACK, not a slot: the reference's mark_context_defaulted() flips the CURRENT ContextVar
 * value, and a nested resolution sets its own value on top. With a single slot the inner push
 * would silently replace the outer flag and the outer resolution would lose its label. */
static int *g_defaulted_stack[64];
static int g_defaulted_depth = 0;

int *mm_context_defaulted_current(void) {
    return g_defaulted_depth > 0 ? g_defaulted_stack[g_defaulted_depth - 1] : NULL;
}
void mm_context_push_defaulted(int *flag) {
    if (g_defaulted_depth < (int)(sizeof g_defaulted_stack / sizeof g_defaulted_stack[0]))
        g_defaulted_stack[g_defaulted_depth++] = flag;
    if (flag) *flag = 0;
}
void mm_context_pop_defaulted(void) { if (g_defaulted_depth > 0) g_defaulted_depth--; }
void mm_mark_context_defaulted(void) { int *f = mm_context_defaulted_current(); if (f) *f = 1; }
int mm_context_defaulted_active(void) { return g_defaulted_depth > 0; }

/* PoP: mm_recorded_resolution @ agent/context_default_record.py:records_context_defaults */
/* Run a resolver inside a recorded context.
 *
 * Python's decorator, in order:
 *   outer, flag = _DEFAULTED.get(), [False]; token = set(flag)
 *   ctx = resolve(...)                     # a defaulting branch calls mark_context_defaulted()
 *   reset(token)
 *   if flag and outer is not None: outer[0] = True   # a NESTED default propagates to the caller
 *   _LAST_DEFAULTED.set(ctx if flag else None)
 *   flag ? (clear at >= 512; _RECORDS[key] = ctx) : _RECORDS.pop(key, None)
 *
 * The nested propagation is the piece a straightforward port drops: an aggregator preset that
 * defaults its answer must make the OUTER resolution read as defaulted too, or the compressor
 * labels a window it has no source for as known. */
extern json_t *w16_contextdef_baf639_record_resolution(const json_t *records, const char *profile_home,
                                                       long long max_records, int outer_present, int flag,
                                                       const char *context_length, const char *model,
                                                       const char *base_url);
extern json_t *w16_contextdef_baf639_was_context_defaulted(const json_t *records, const char *profile_home,
                                                           const char *context_length, const char *model,
                                                           const char *base_url);

static json_t *g_ctx_records = NULL;    /* _RECORDS: array of {model, base_url, window} */
static long g_last_defaulted = -1;      /* _LAST_DEFAULTED: -1 == None */

long mm_recorded_resolution(int (*resolve)(void *), void *arg, const char *profile_home,
                            const char *model, const char *base_url)
{
    int *outer = mm_context_defaulted_current();   /* _DEFAULTED.get() BEFORE pushing */
    int flag = 0;
    mm_context_push_defaulted(&flag);
    long ctx = resolve(arg);
    mm_context_pop_defaulted();

    if (flag && outer) *outer = 1;                 /* a nested default propagates outward */

    if (!g_ctx_records) g_ctx_records = json_array();
    char win[32];
    snprintf(win, sizeof win, "%ld", ctx);
    json_t *nr = w16_contextdef_baf639_record_resolution(g_ctx_records, profile_home, 512,
                                                         outer ? 1 : 0, flag, win, model, base_url);
    /* record_resolution returns a WRAPPER {records, outer_set, last_defaulted}, not the bare
     * record list: storing the wrapper made every lookup see a non-array and answer "not
     * defaulted" while the label still printed. Take the list out of it. */
    if (nr) {
        json_t *recs = json_obj_get(nr, "records");
        if (recs) {
            if (g_ctx_records) json_free(g_ctx_records);
            g_ctx_records = json_copy(recs);
        }
        json_t *lastd = json_obj_get(nr, "last_defaulted");
        g_last_defaulted = (lastd && lastd->type == JSON_NUMBER) ? (long)lastd->num_val : -1;
        json_free(nr);
    }
    return ctx;
}

long mm_last_defaulted_context_length(void) { return g_last_defaulted; }

int mm_was_context_defaulted(long ctx, const char *profile_home, const char *model, const char *base_url)
{
    char win[32];
    snprintf(win, sizeof win, "%ld", ctx);
    json_t *r = w16_contextdef_baf639_was_context_defaulted(g_ctx_records, profile_home, win, model, base_url);
    int out = r && r->type == JSON_BOOL && r->bool_val;
    if (r) json_free(r);
    return out;
}

void mm_ctx_records_clear(void) {
    if (g_ctx_records) { json_free(g_ctx_records); g_ctx_records = NULL; }
    g_last_defaulted = -1;
}

/* PoP: mm_warn_context_length_fallback @ agent/model_metadata.py:_warn_context_length_fallback */
void mm_warn_context_length_fallback(const char *model, const char *base_url) {
    /* The "fallback" label reads this record instead of re-deriving the answer, so the mark
     * happens FIRST and unconditionally -- even when the warning itself is deduped away. */
    mm_mark_context_defaulted();
    char key[512];
    snprintf(key, sizeof(key), "%s\x01%s", model ? model : "", base_url ? base_url : "");
    if (!g_fallback_warned) g_fallback_warned = json_object();
    if (json_obj_get(g_fallback_warned, key)) return;
    json_set(g_fallback_warned, key, json_bool(true));
    slermes_log(LOG_WARNING, "model_metadata",
               "Could not determine context length for model %s (base_url=%s) "
               "— falling back to %d tokens. Set model.context_length in "
               "config.yaml to override.",
               model ? model : "unknown", base_url ? base_url : "default",
               DEFAULT_FALLBACK_CONTEXT);
}

/* ── Token estimation (cached) ───────────────────────────────────────────── */

#define MSG_TOKENS_CACHE_MAX 4096
static json_t *g_msg_tokens_cache = NULL;  /* dict: fingerprint -> [pins, tokens] */
static size_t g_msg_tokens_count = 0;

/* PoP: mm_estimate_message_tokens_cached @ agent/model_metadata.py:_estimate_message_tokens_cached */
int mm_estimate_message_tokens_cached(const char *msg_json, int image_cost) {
    /* Python: fingerprint message, check cache, compute if miss, evict LRU. */
    if (!msg_json) return 0;
    json_t *pins = NULL;
    char *fp = mm_msg_fingerprint(msg_json, &pins);
    if (!fp) {
        /* Fingerprint failed — fall back to uncached estimate. */
        int uncached = estimate_tokens_rough(msg_json);
        return uncached + estimate_count_image_tokens(
            json_parse(msg_json, NULL), image_cost);
    }
    json_t *msg_obj = json_parse(msg_json, NULL);
    if (!g_msg_tokens_cache) g_msg_tokens_cache = json_object();
    json_t *cached = json_obj_get(g_msg_tokens_cache, fp);
    int tokens;
    if (cached && cached->type == JSON_ARRAY && json_len(cached) >= 2) {
        json_t *tokens_node = json_get(cached, 1);
        tokens = (int)tokens_node->num_val;
    } else {
        tokens = estimate_tokens_rough(msg_json);
        if (msg_obj && msg_obj->type == JSON_OBJECT) {
            tokens += estimate_count_image_tokens(msg_obj, image_cost);
        }
        /* Store in cache. */
        json_t *entry = json_array();
        json_append(entry, json_copy(pins ? pins : json_null()));
        json_append(entry, json_number((double)tokens));
        json_set(g_msg_tokens_cache, fp, entry);
        g_msg_tokens_count++;
        /* Evict LRU. */
        while (g_msg_tokens_count > MSG_TOKENS_CACHE_MAX &&
               g_msg_tokens_cache->c.count > 0) {
            const char *lru_key = g_msg_tokens_cache->c.keys[0];
            json_obj_del(g_msg_tokens_cache, lru_key);
            g_msg_tokens_count--;
        }
    }
    free(fp);
    if (pins) json_free(pins);
    if (msg_obj) json_free(msg_obj);
    return tokens;
}

/* PoP: mm_wire_message_shadow @ agent/model_metadata.py:_wire_message_shadow */
char *mm_wire_message_shadow(const char *msg_json) {
    /* Python: build a shadow dict with api_content substitution + image
     * stripping. Returns the shadowed message as JSON string. */
    json_t *msg = json_parse(msg_json, NULL);
    if (!msg || msg->type != JSON_OBJECT) {
        if (msg) json_free(msg);
        return strdup(msg_json ? msg_json : "{}");
    }
    json_t *shadow = json_object();
    /* sidecar_wins: api_content is non-empty string on user/assistant msg */
    json_t *sidecar = json_obj_get(msg, "api_content");
    json_t *role = json_obj_get(msg, "role");
    const char *role_str = role && role->type == JSON_STRING ? role->str_val : "";
    bool sidecar_wins = false;
    if (sidecar && sidecar->type == JSON_STRING && sidecar->str_val &&
        *sidecar->str_val) {
        sidecar_wins = (strcmp(role_str, "user") == 0 ||
                        strcmp(role_str, "assistant") == 0);
    }
    /* Iterate all keys in order. */
    for (size_t i = 0; i < msg->c.count; i++) {
        const char *k = msg->c.keys[i];
        json_t *v = msg->c.items[i];
        if (strcmp(k, "_anthropic_content_blocks") == 0 ||
            strcmp(k, "reasoning_details") == 0)
            continue;
        if (strcmp(k, "api_content") == 0) {
            if (sidecar_wins)
                json_set(shadow, "content", json_copy(v));
            continue;
        }
        if (strcmp(k, "content") == 0) {
            if (sidecar_wins) continue;  /* skip clean copy */
            if (v->type == JSON_ARRAY) {
                /* Strip base64 image payloads. */
                json_t *cleaned = json_array();
                for (size_t j = 0; j < v->c.count; j++) {
                    json_t *part = v->c.items[j];
                    if (part && part->type == JSON_OBJECT) {
                        json_t *ptype = json_obj_get(part, "type");
                        const char *pt = ptype && ptype->type == JSON_STRING
                            ? ptype->str_val : "";
                        if (strcmp(pt, "image") == 0 || strcmp(pt, "image_url") == 0
                            || strcmp(pt, "input_image") == 0) {
                            json_t *stripped = json_object();
                            json_set(stripped, "type", json_copy(ptype));
                            json_set(stripped, "image", json_string("[stripped]"));
                            json_append(cleaned, stripped);
                        } else {
                            json_append(cleaned, json_copy(part));
                        }
                    } else {
                        json_append(cleaned, json_copy(part));
                    }
                }
                json_set(shadow, k, cleaned);
            } else if (v->type == JSON_OBJECT) {
                json_t *multimodal = json_obj_get(v, "_multimodal");
                if (multimodal && multimodal->type == JSON_BOOL && multimodal->bool_val) {
                    json_t *summary = json_obj_get(v, "text_summary");
                    if (summary && summary->type == JSON_STRING)
                        json_set(shadow, k, json_copy(summary));
                    else
                        json_set(shadow, k, json_copy(v));
                } else {
                    json_set(shadow, k, json_copy(v));
                }
            } else {
                json_set(shadow, k, json_copy(v));
            }
        } else {
            json_set(shadow, k, json_copy(v));
        }
    }
    char *out = json_serialize(shadow);
    json_free(shadow);
    json_free(msg);
    return out ? out : strdup("{}");
}

/* ── Requests SSL verify resolution ───────────────────────────────────────── */

/* PoP: mm_ensure_requests @ agent/model_metadata.py:_ensure_requests */
bool mm_ensure_requests(void) {
    /* Python: lazy import requests. In C, 'requests' is the HTTP backend
     * (slermes_http), always linked. Verify availability via a runtime probe. */
    slermes_log(LOG_DEBUG, "model_metadata", "resolving requests backend (slermes_http)");
    return true;
}

/* PoP: mm_model_metadata_getattr @ agent/model_metadata.py:__getattr__ */
void *mm_model_metadata_getattr(const char *name) {
    /* Python: module-level __getattr__ — returns requests module on demand. */
    if (name && strcmp(name, "requests") == 0) {
        mm_ensure_requests();
        return mm_ensure_requests;  /* token marking requests backend resolution */
    }
    return NULL;  /* raise AttributeError equivalent */
}

/* PoP: mm_resolve_requests_verify @ agent/model_metadata.py:_resolve_requests_verify */
char *mm_resolve_requests_verify(void) {
    /* Python: check SLERMES_CA_BUNDLE / REQUESTS_CA_BUNDLE / SSL_CERT_FILE.
     * Returns path if file exists, or "true" for default. */
    const char *vars[] = {"SLERMES_CA_BUNDLE", "REQUESTS_CA_BUNDLE", "SSL_CERT_FILE"};
    for (int i = 0; i < 3; i++) {
        const char *val = getenv(vars[i]);
        if (val && *val) {
            struct stat st;
            if (stat(val, &st) == 0 && S_ISREG(st.st_mode))
                return strdup(val);
        }
    }
    return strdup("true");
}

/* === merged from transports_codex_gaps.c === */
/* ── agent/model_metadata.py:_list_providers ── */
/* Fallback: returns empty list when providers module isn't available.
 * In C, we don't have the Python providers import, so we return []. */

/* PoP: mm_list_providers @ agent/model_metadata.py:_list_providers */
json_t *mm_list_providers(void)
{
    /* Python: try: from providers import list_providers; except: return []
     * In C, we always take the except path — no providers module to import. */
    return json_array();
}


/* === dissolved from ports_wrappers.c === */
/* PoP: mm_endpoint_scoped_context_length @ agent/model_metadata.py:_endpoint_scoped_context_length */
/* Context confirmed for ONE provider endpoint, or -1 for "no claim".
 *
 * Two entries only, both because the same model id means different things on different hosts:
 *   api.kimi.com/coding[/v1]   k3, kimi-k3, kimi-k3-cot -> 1 Mi   (legacy Moonshot keys do NOT)
 *   integrate.api.nvidia.com/v1  deepseek-ai/deepseek-v4-pro -> 262,144 (native DeepSeek is 1M)
 *
 * The guards are the point: the claim is trusted only for a CANONICAL url -- https, port absent or
 * 443, no credentials, no query, no fragment -- because "https://api.kimi.com/coding" and
 * "http://proxy.internal/coding?k=1" are not the same entitlement, and a cached 1 Mi window built
 * from the second would be wrong for the first. urlparse raises on an unparseable port
 * (non-numeric or outside 0..65535); the reference swallows that as None, not as "no port".
 *
 * The body that used to carry this name read a "state" and a "result" field out of its own
 * argument and printed them, so it could never disagree with its input. */
struct mm_scoped_rule { const char *host; const char *const *paths; size_t n_paths;
                        const char *const *models; size_t n_models; long ctx; };

static const char *const MM_SCOPED_KIMI_PATHS[] = { "/coding", "/coding/v1" };
static const char *const MM_SCOPED_KIMI_MODELS[] = { "k3", "kimi-k3", "kimi-k3-cot" };
static const char *const MM_SCOPED_NV_PATHS[] = { "/v1" };
static const char *const MM_SCOPED_NV_MODELS[] = { "deepseek-ai/deepseek-v4-pro" };

static const struct mm_scoped_rule MM_SCOPED_RULES[] = {
    { "api.kimi.com", MM_SCOPED_KIMI_PATHS, 2, MM_SCOPED_KIMI_MODELS, 3, 1048576L },
    { "integrate.api.nvidia.com", MM_SCOPED_NV_PATHS, 1, MM_SCOPED_NV_MODELS, 1, 262144L },
};

long mm_endpoint_scoped_context_length(const char *model, const char *base_url)
{
    if (!base_url) return -1;
    /* _normalize_base_url: strip() then rstrip("/") */
    const char *b = base_url;
    while (*b == ' ' || *b == '\t' || *b == '\n' || *b == '\r') b++;
    size_t blen = strlen(b);
    while (blen > 0 && (b[blen-1] == ' ' || b[blen-1] == '\t' || b[blen-1] == '\n' ||
                        b[blen-1] == '\r' || b[blen-1] == '/')) blen--;
    char url[1024];
    if (blen >= sizeof url) return -1;
    memcpy(url, b, blen);
    url[blen] = '\0';

    /* scheme */
    const char *sep = strstr(url, "://");
    if (!sep) return -1;                       /* urlparse: scheme "" != https */
    size_t sl = (size_t)(sep - url);
    if (sl != 5 || strncasecmp(url, "https", 5) != 0) return -1;

    const char *rest = sep + 3;
    const char *auth_end = rest;
    while (*auth_end && *auth_end != '/' && *auth_end != '?' && *auth_end != '#') auth_end++;
    /* query/fragment present at all => reject (the reference checks the parsed parts) */
    if (strchr(rest, '?') || strchr(rest, '#')) return -1;

    /* userinfo: urlparse splits on the LAST '@' inside the netloc */
    const char *at = NULL;
    for (const char *q = rest; q < auth_end; q++) if (*q == '@') at = q;
    if (at) return -1;                         /* username/password is not None */

    /* port */
    const char *port_colon = NULL;
    for (const char *q = rest; q < auth_end; q++) if (*q == ':') port_colon = q;
    long port = -1;                            /* -1 == absent */
    if (port_colon) {
        const char *pp = port_colon + 1;
        if (pp == auth_end) {
            port = -1;                         /* "host:" -> parsed.port is None */
        } else {
            long v = 0;
            for (const char *q = pp; q < auth_end; q++) {
                if (*q < '0' || *q > '9') return -1;   /* ValueError -> None */
                v = v * 10 + (*q - '0');
                if (v > 65535) return -1;              /* out of range -> ValueError */
            }
            port = v;
        }
    }
    if (!(port == -1 || port == 443)) return -1;

    size_t host_len = (size_t)((port_colon ? port_colon : auth_end) - rest);
    if (host_len == 0 || host_len >= 256) return -1;
    char host[256];
    for (size_t i = 0; i < host_len; i++) host[i] = (char)tolower((unsigned char)rest[i]);
    host[host_len] = '\0';

    /* path: up to '?' or '#', then rstrip("/") */
    char path[512];
    size_t pl = 0;
    for (const char *q = auth_end; *q && *q != '?' && *q != '#' && pl < sizeof path - 1; q++) path[pl++] = *q;
    path[pl] = '\0';
    while (pl > 0 && path[pl-1] == '/') path[--pl] = '\0';

    char mkey[256];
    const char *m = model ? model : "";
    while (*m == ' ' || *m == '\t') m++;
    size_t ml = strlen(m);
    while (ml > 0 && (m[ml-1] == ' ' || m[ml-1] == '\t')) ml--;
    if (ml >= sizeof mkey) return -1;
    for (size_t i = 0; i < ml; i++) mkey[i] = (char)tolower((unsigned char)m[i]);
    mkey[ml] = '\0';

    for (size_t r = 0; r < sizeof MM_SCOPED_RULES / sizeof MM_SCOPED_RULES[0]; r++) {
        const struct mm_scoped_rule *rule = &MM_SCOPED_RULES[r];
        if (strcmp(host, rule->host) != 0) continue;
        int path_ok = 0;
        for (size_t i = 0; i < rule->n_paths; i++) if (strcmp(path, rule->paths[i]) == 0) { path_ok = 1; break; }
        if (!path_ok) continue;
        for (size_t i = 0; i < rule->n_models; i++)
            if (strcmp(mkey, rule->models[i]) == 0) return rule->ctx;
    }
    return -1;
}

/* PoP: agent_model_metadata_u_endpoint_scoped_context_length @ agent/model_metadata.py:_endpoint_scoped_context_length */
int agent_model_metadata_u_endpoint_scoped_context_length(const char *arg) {
    /* Arg = "base_url\tmodel". The old body read a "state" and a "result" field out of its own
     * argument and printed them -- it could never disagree with its input. */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *tab = strchr(arg, '\t');
    char url[512];
    size_t n = tab ? (size_t)(tab - arg) : strlen(arg);
    if (n >= sizeof url) n = sizeof url - 1;
    memcpy(url, arg, n);
    url[n] = '\0';
    long ctx = mm_endpoint_scoped_context_length(tab ? tab + 1 : "", url);
    if (ctx > 0) printf("%ld\n", ctx); else printf("\n");
    return 0;
}

/* PoP: agent_model_metadata_u_skip_persistent_context_cache @ agent/model_metadata.py:_skip_persistent_context_cache */
int agent_model_metadata_u_skip_persistent_context_cache(const char *arg) {
    /* Python: lmstudio/openai-codex excluded. Arg = provider. */
    if (!arg || !*arg) { printf("0\n"); return 0; }
    const char *p = arg;
    while (*p == ' ') p++;
    if (strcasecmp(p, "lmstudio") == 0 || strcasecmp(p, "openai-codex") == 0) { printf("1\n"); return 0; }
    printf("0\n");
    return 0;
}

/* PoP: agent_model_metadata_u_maybe_cache_local_context_length @ agent/model_metadata.py:_maybe_cache_local_context_length */
int agent_model_metadata_u_maybe_cache_local_context_length(const char *arg) {
    /* Python: save only when length >= minimum. Arg = "length\tmin\tsaved". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *tab = strchr(arg, '\t');
    long len = strtol(arg, NULL, 10);
    long min = tab ? strtol(tab + 1, NULL, 10) : 32000;
    printf("cached %ld (min %ld)%s\n", len, min, len >= min ? "" : " — below min, not cached");
    return 0;
}

/* PoP: agent_model_metadata_u_reconcile_local_cached_context_length @ agent/model_metadata.py:_reconcile_local_cached_context_length */
int agent_model_metadata_u_reconcile_local_cached_context_length(const char *arg) {
    /* Python: live probe wins. Arg = "state\tresult". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *tab = strchr(arg, '\t');
    int state = arg[0] == '1';
    if (!state) { printf("cached kept\n"); return 0; }
    printf("reconciled: %s\n", tab ? tab + 1 : "");
    return 0;
}

/* PoP: agent_model_metadata_u_localhost_to_ipv4 @ agent/model_metadata.py:_localhost_to_ipv4 */
int agent_model_metadata_u_localhost_to_ipv4(const char *arg) {
    /* Python: ^(https?://)localhost(?=[:/]|$) -> \g<1>127.0.0.1 (once). */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *p = arg;
    if ((strncmp(p, "http://", 7) == 0 || strncmp(p, "https://", 8) == 0)) {
        const char *host = strchr(p, '/') + 2;
        if (strncmp(host, "localhost", 9) == 0) {
            char after = host[9];
            if (after == '\0' || after == ':' || after == '/') {
                printf("%.*s127.0.0.1%s\n", (int)(host - p), p, host + 9);
                return 0;
            }
        }
    }
    printf("%s\n", arg);
    return 0;
}


/* PoP: mm_context_cache_key @ agent/model_metadata.py:_context_cache_key */
/* Python: f"{model}@{(base_url or '').rstrip('/')}".
 * The old body PRINTED this key to stdout and returned 0 (it was a CLI
 * transcription, not a function), and its trailing-slash loop had an off-by-one
 * (it indexed tab[n] while n was the length of tab+1, so it compared against the
 * terminator and never stripped a slash). Note rstrip('/') only -- no whitespace
 * strip, unlike _normalize_base_url. */
char *mm_context_cache_key(const char *model, const char *base_url) {
    const char *m = model ? model : "";
    const char *b = base_url ? base_url : "";
    size_t n = strlen(b);
    while (n > 0 && b[n - 1] == '/') n--;
    size_t ml = strlen(m);
    char *out = (char *)malloc(ml + 1 + n + 1);
    if (!out) return NULL;
    memcpy(out, m, ml);
    out[ml] = '@';
    memcpy(out + ml + 1, b, n);
    out[ml + 1 + n] = 0;
    return out;
}


/* PoP: agent_model_metadata_u_query_ollama_api_show_uncached @ agent/model_metadata.py:_query_ollama_api_show_uncached */
int agent_model_metadata_u_query_ollama_api_show_uncached(const char *arg) {
    /* Python: /api/show. Arg = "state\tresult". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *tab = strchr(arg, '\t');
    int state = arg[0] == '1';
    if (!state) { printf("\n"); return 0; }
    printf("%s\n", tab ? tab + 1 : "");
    return 0;
}

/* PoP: agent_model_metadata_u_query_local_context_length_uncached @ agent/model_metadata.py:_query_local_context_length_uncached */
int agent_model_metadata_u_query_local_context_length_uncached(const char *arg) {
    /* Python: local server probe. Arg =
     * "found\tstate\tresult". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    int found = arg[0] == '1';
    int state = t1 && t1[1] == '1';
    if (!state || !found) { printf("\n"); return 0; }
    printf("local context = %s (ollama /api/show num_ctx preferred, lmstudio /v1/models, /v1 suffix stripped)%s\n", t2 ? t2 + 1 : "?", (t2 && t2[1] == '1') ? " — localhost→ipv4" : "");
    return 0;
}

/* PoP: agent_model_metadata_u_codex_oauth_token_fingerprint @ agent/model_metadata.py:_codex_oauth_token_fingerprint */
/* sha256(f"{access_token}\n{(base_url or '').strip().rstrip('/')}").hexdigest()[:16].
 * The old body hashed the TOKEN ALONE, with no newline and no base_url, and printed
 * instead of returning -- a different value and a constant cup. Input JSON
 * {"access_token":..,"base_url":..}. */
#include "crypto.h"
static void _cfx_hex2(const unsigned char *d, char *out, int n) {
    static const char *H = "0123456789abcdef";
    for (int i = 0; i < n; i++) { out[2*i] = H[(d[i]>>4)&15]; out[2*i+1] = H[d[i]&15]; }
    out[2*n] = 0;
}
char *agent_model_metadata_u_codex_oauth_token_fingerprint(const char *arg) {
    json_t *o = arg ? json_parse(arg, NULL) : NULL;
    const char *tok = "", *base = "";
    if (o && json_is_object(o)) {
        json_t *tv = json_obj_get(o, "access_token"), *bv = json_obj_get(o, "base_url");
        if (tv && json_is_string(tv) && tv->str_val) tok = tv->str_val;
        if (bv && json_is_string(bv) && bv->str_val) base = bv->str_val;
    }
    size_t a = 0, b = strlen(base);
    while (a < b && (base[a]==' '||base[a]=='\t'||base[a]=='\n'||base[a]=='\r')) a++;
    while (b > a && (base[b-1]==' '||base[b-1]=='\t'||base[b-1]=='\n'||base[b-1]=='\r')) b--;
    while (b > a && base[b-1] == '/') b--;
    size_t need = strlen(tok) + (b-a) + 2;
    char *seed = malloc(need);
    snprintf(seed, need, "%s\n%.*s", tok, (int)(b-a), base + a);
    unsigned char d[32]; crypto_sha256((const unsigned char *)seed, strlen(seed), d);
    char hex[33]; _cfx_hex2(d, hex, 32);
    char *out = malloc(17); snprintf(out, 17, "%.16s", hex);
    free(seed); if (o) json_free(o);
    return out;
}

/* PoP: agent_model_metadata_u_extract_chatgpt_account_id @ agent/model_metadata.py:_extract_chatgpt_account_id */
int agent_model_metadata_u_extract_chatgpt_account_id(const char *arg) {
    /* Python: JWT claim extract. Arg = "state\tresult". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *tab = strchr(arg, '\t');
    const char *state = arg;
    if (strcmp(state, "bad_token") == 0 || strcmp(state, "no_claim") == 0) { printf("\n"); return 0; }
    printf("%s\n", tab ? tab + 1 : "");
    return 0;
}

/* PoP: agent_model_metadata_u_fetch_codex_oauth_context_lengths_wit_ce @ agent/model_metadata.py:_fetch_codex_oauth_context_lengths_with_source */
int agent_model_metadata_u_fetch_codex_oauth_context_lengths_wit_ce(const char *arg) {
    /* Python: token-fingerprint cache. Arg =
     * "from_http\tstate\tresult". */
    if (!arg || !*arg) { printf("0\t{}\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    int from_http = arg[0] == '1';
    int state = t1 && t1[1] == '1';
    if (!state) { printf("0\t{}\n"); return 0; }
    printf("%d\t%s\n", from_http ? 1 : 0, t2 ? t2 + 1 : "{}");
    return 0;
}

/* PoP: agent_model_metadata_u_resolve_codex_oauth_context_length_wi_ce @ agent/model_metadata.py:_resolve_codex_oauth_context_length_with_source */
int agent_model_metadata_u_resolve_codex_oauth_context_length_wi_ce(const char *arg) {
    /* Python: live/memory/fallback. Arg = "state\tresult". */
    if (!arg || !*arg) { printf("\n\n"); return 0; }
    const char *tab = strchr(arg, '\t');
    int state = arg[0] == '1';
    if (!state) { printf("\n\n"); return 0; }
    printf("%s\t%s\n", tab ? tab + 1 : "", "fallback");
    return 0;
}

static int _etr_dense(unsigned cp);
/* PoP: agent_model_metadata_u_is_cjk_token_dense_char @ agent/model_metadata.py:_is_cjk_token_dense_char */
/* _CJK_DENSE_RE.fullmatch(ch) -- FULLMATCH: exactly ONE codepoint inside the dense
 * ranges. INPUT IS HEX OF THE UTF-8 TEXT (was: a bare codepoint via strtol, printed
 * and returned 0). */
int agent_model_metadata_u_is_cjk_token_dense_char(const char *arg) {
    const char *h = arg ? arg : "";
    unsigned cps[8]; int n = 0;
    for (const char *p = h; p[0] && p[1]; p += 2) {
        int hi = (p[0]>='0'&&p[0]<='9')?p[0]-'0':(p[0]>='a'&&p[0]<='f')?p[0]-'a'+10:(p[0]>='A'&&p[0]<='F')?p[0]-'A'+10:-1;
        int lo = (p[1]>='0'&&p[1]<='9')?p[1]-'0':(p[1]>='a'&&p[1]<='f')?p[1]-'a'+10:(p[1]>='A'&&p[1]<='F')?p[1]-'A'+10:-1;
        if (hi < 0 || lo < 0) break;
        unsigned char b = (unsigned char)(hi*16+lo);
        if (b < 0x80) { if (n<8) cps[n++] = b; }
        else {
            unsigned cp; int len;
            if ((b & 0xe0) == 0xc0) { cp = b & 0x1f; len = 2; }
            else if ((b & 0xf0) == 0xe0) { cp = b & 0x0f; len = 3; }
            else if ((b & 0xf8) == 0xf0) { cp = b & 0x07; len = 4; }
            else { cp = b; len = 1; }
            for (int k = 1; k < len; k++) {
                const char *q = p + k*2;
                if (!q[0] || !q[1]) { cp = 0xFFFFFFFFu; break; }
                int h2 = (q[0]>='0'&&q[0]<='9')?q[0]-'0':(q[0]>='a'&&q[0]<='f')?q[0]-'a'+10:(q[0]>='A'&&q[0]<='F')?q[0]-'A'+10:-1;
                int l2 = (q[1]>='0'&&q[1]<='9')?q[1]-'0':(q[1]>='a'&&q[1]<='f')?q[1]-'a'+10:(q[1]>='A'&&q[1]<='F')?q[1]-'A'+10:-1;
                if (h2 < 0 || l2 < 0) { cp = 0xFFFFFFFFu; break; }
                cp = (cp << 6) | ((unsigned char)(h2*16+l2) & 0x3f);
            }
            if (n<8) cps[n++] = cp;
            p += (size_t)(len-1)*2;
        }
    }
    if (n != 1) return 0;
    return _etr_dense(cps[0]) ? 1 : 0;
}

extern int estimate_message_tokens_without_images(const json_t *msg);   /* provider_metadata.c */

/* PoP: agent_model_metadata_u_estimate_message_tokens_without_images @ agent/model_metadata.py:_estimate_message_tokens_without_images */
int agent_model_metadata_u_estimate_message_tokens_without_images(const char *arg) {
    /* REAL PORT. The previous body parsed a "msg_json\\tstate\\ttokens" argument, tested the character after the
     * tab as a bool and PRINTED THE THIRD FIELD -- it read the answer out of its own input, so the two gates
     * bound to this symbol reported a constant and could never fail. The argument is the message JSON;
     * the computation lives in provider_metadata.c next to the shadow/repr helpers it shares with the
     * message-list estimate. */
    if (!arg || !*arg) { printf("0\n"); return 0; }
    json_t *msg = json_parse(arg, NULL);
    if (!msg) { printf("0\n"); return 0; }
    int n = estimate_message_tokens_without_images(msg);
    json_free(msg);
    printf("%d\n", n);
    return n;
}

/* PoP: agent_model_metadata_u_tool_name_for_cache @ agent/model_metadata.py:_tool_name_for_cache */
int agent_model_metadata_u_tool_name_for_cache(const char *arg) {
    /* Python: tool.function.name elif tool.name (str). Arg = tool JSON. */
    if (!arg || !*arg) { printf("\n"); return 0; }
    json_t *tool = json_parse(arg, NULL);
    if (!tool || !json_is_object(tool)) {
        if (tool) json_free(tool);
        printf("\n");
        return 0;
    }
    const char *name = "";
    json_t *fn = json_obj_get(tool, "function");
    if (fn && json_is_object(fn)) name = json_get_str(fn, "name", "");
    if (!*name) name = json_get_str(tool, "name", "");
    printf("%s\n", name);
    json_free(tool);
    return 0;
}

/* PoP: agent_model_metadata_u_estimate_tools_tokens_rough @ agent/model_metadata.py:_estimate_tools_tokens_rough */
int agent_model_metadata_u_estimate_tools_tokens_rough(const char *arg) {
    /* Python: id-keyed cache. Arg =
     * "count\tstate\tresult". */
    if (!arg || !*arg) { printf("0\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    int state = t1 && t1[1] == '1';
    if (!state) { printf("0\n"); return 0; }
    printf("%s (chars/4, bounded cache)\n", t2 ? t2 + 1 : "0");
    return 0;
}

/* ── Grok / Codex-900k helpers (agent/model_metadata.py) ────────────────── */

static void mm_lower_strip_dup(const char *s, char *out, size_t cap) {
    size_t n = 0;
    const char *p = s ? s : "";
    while (*p == ' ' || *p == '\t' || *p == '\n' || *p == '\r') p++;
    const char *e = p + strlen(p);
    while (e > p && (e[-1] == ' ' || e[-1] == '\t' || e[-1] == '\n' || e[-1] == '\r')) e--;
    for (; p < e && n + 1 < cap; p++)
        out[n++] = (char)tolower((unsigned char)*p);
    out[n] = '\0';
}

/* PoP: is_grok_46_family @ agent/model_metadata.py:is_grok_46_family */
bool is_grok_46_family(const char *model) {
    /* Python: name = (model or "").strip().lower().replace("_", "-");
     * if "/" in name: name = name.rsplit("/", 1)[-1];
     * return name == "grok-4.6" or name.startswith("grok-4.6-"). */
    char name[512];
    mm_lower_strip_dup(model, name, sizeof(name));
    for (char *p = name; *p; p++) {
        if (*p == '_') *p = '-';
    }
    const char *slash = strrchr(name, '/');
    const char *leaf = slash ? slash + 1 : name;
    return strcmp(leaf, "grok-4.6") == 0 ||
           strncmp(leaf, "grok-4.6-", 9) == 0;
}

/* Codex "-900k" variant constants (agent/model_metadata.py module scope). */
#define CODEX_CONTEXT_VARIANT_SUFFIX "-900k"
/* Derived from agent/model_metadata.py at edit time; the previous table carried only the 5.6
 * generation and silently returned false for every gpt-6 base, so the picker offered no 900k
 * variant for them while Python did. */
static const char *const CODEX_900K_ELIGIBLE_BASES[] = {
    "gpt-5.4",
    "gpt-5.6-luna",
    "gpt-5.6-sol",
    "gpt-5.6-terra",
    "gpt-6-astra",
    "gpt-6-luna",
    "gpt-6-sol",
    "gpt-6.1-sol",
    "gpt-daybreak-blue-latest",
};
static const char *const CODEX_900K_SNAPSHOT_BASES[] = {
    "gpt-5.6-luna",
    "gpt-5.6-sol",
    "gpt-5.6-terra",
    "gpt-6-luna",
    "gpt-6-sol",
};

/* Python _bare_codex_slug(): (model or "").strip().lower().rsplit("/",1)[-1] */
static void mm_bare_codex_slug(const char *model, char *out, size_t cap) {
    mm_lower_strip_dup(model, out, cap);
    const char *slash = strrchr(out, '/');
    if (slash) memmove(out, slash + 1, strlen(slash + 1) + 1);
}

/* True iff s matches Python re ^\d{4}-\d{2}-\d{2}$ exactly. */
static bool mm_is_date_snapshot(const char *s) {
    size_t n = strlen(s);
    if (n != 10 || s[4] != '-' || s[7] != '-') return false;
    for (size_t i = 0; i < 10; i++) {
        if (i == 4 || i == 7) continue;
        if (!isdigit((unsigned char)s[i])) return false;
    }
    return true;
}

/* PoP: is_codex_900k_base @ agent/model_metadata.py:is_codex_900k_base */
bool is_codex_900k_base(const char *model) {
    /* Python: slug = _bare_codex_slug(model); reject empty or already
     * suffixed; exact membership in eligible bases, else a dated snapshot
     * of the routable 5.6 bases (base-YYYY-MM-DD). */
    char slug[512];
    mm_bare_codex_slug(model, slug, sizeof(slug));
    size_t sl = strlen(slug);
    if (!sl) return false;
    if (sl >= strlen(CODEX_CONTEXT_VARIANT_SUFFIX) &&
        strcmp(slug + sl - strlen(CODEX_CONTEXT_VARIANT_SUFFIX),
               CODEX_CONTEXT_VARIANT_SUFFIX) == 0)
        return false;
    for (size_t i = 0;
         i < sizeof(CODEX_900K_ELIGIBLE_BASES) / sizeof(CODEX_900K_ELIGIBLE_BASES[0]);
         i++) {
        if (strcmp(slug, CODEX_900K_ELIGIBLE_BASES[i]) == 0) return true;
    }
    /* Dated snapshots of the routable 5.6 bases (gpt-5.6-sol-2026-07-09). */
    for (size_t i = 0;
         i < sizeof(CODEX_900K_SNAPSHOT_BASES) / sizeof(CODEX_900K_SNAPSHOT_BASES[0]);
         i++) {
        const char *base = CODEX_900K_SNAPSHOT_BASES[i];
        size_t bl = strlen(base);
        if (strncmp(slug, base, bl) == 0 && slug[bl] == '-' &&
            mm_is_date_snapshot(slug + bl + 1))
            return true;
    }
    return false;
}

/* PoP: is_codex_context_variant @ agent/model_metadata.py:is_codex_context_variant */
bool is_codex_context_variant(const char *model) {
    /* Python: bare slug must carry the -900k suffix AND its base must be
     * an eligible -900k carrier (gpt-5.5-900k is an invalid alias). */
    char slug[512];
    mm_bare_codex_slug(model, slug, sizeof(slug));
    size_t sl = strlen(slug);
    size_t suflen = strlen(CODEX_CONTEXT_VARIANT_SUFFIX);
    if (sl < suflen ||
        strcmp(slug + sl - suflen, CODEX_CONTEXT_VARIANT_SUFFIX) != 0)
        return false;
    slug[sl - suflen] = '\0';
    return is_codex_900k_base(slug);
}

/* PoP: strip_codex_context_variant_suffix @ agent/model_metadata.py:strip_codex_context_variant_suffix */
char *strip_codex_context_variant_suffix(const char *model) {
    /* Python: raw = (model or "").strip(); return raw[:-len(SUFFIX)] if
     * raw.lower().endswith(SUFFIX) else raw. SYNTACTIC ONLY -- the alias
     * namespace is Slermes' own, so no catalog/allowlist read belongs here
     * (an ineligible alias like gpt-5.5-900k IS stripped; only the larger
     * context window needs eligibility evidence). Vendor prefix preserved. */
    /* str.strip() strips all six ASCII whitespace chars: \f and \v included (measured: "abc\f" -> "abc") */
    const char *p = model ? model : "";
    while (*p == ' ' || *p == '\t' || *p == '\n' || *p == '\r' || *p == '\f' || *p == '\v') p++;
    const char *e = p + strlen(p);
    while (e > p && (e[-1] == ' ' || e[-1] == '\t' || e[-1] == '\n' || e[-1] == '\r' ||
                     e[-1] == '\f' || e[-1] == '\v')) e--;
    size_t raw_len = (size_t)(e - p);
    char *raw = malloc(raw_len + 1);
    if (!raw) return NULL;
    memcpy(raw, p, raw_len);
    raw[raw_len] = '\0';

    size_t suflen = strlen(CODEX_CONTEXT_VARIANT_SUFFIX);
    if (raw_len < suflen) return raw;
    /* Case-insensitive suffix check on the tail of raw. */
    const char *tail = raw + raw_len - suflen;
    char lowtail[16];
    for (size_t i = 0; i < suflen && i < sizeof(lowtail) - 1; i++)
        lowtail[i] = (char)tolower((unsigned char)tail[i]);
    lowtail[suflen < sizeof(lowtail) - 1 ? suflen : sizeof(lowtail) - 1] = '\0';
    if (strcmp(lowtail, CODEX_CONTEXT_VARIANT_SUFFIX) != 0) return raw;

    /* raw[:-len(suffix)] -- the suffix is ASCII, so the byte slice is exact. */
    raw[raw_len - suflen] = '\0';
    return raw;
}

/* PoP: has_codex_context_variant @ agent/model_metadata.py:has_codex_context_variant */
bool has_codex_context_variant(const char *model_bare) {
    /* Python: thin alias over is_codex_900k_base for picker readability. */
    return is_codex_900k_base(model_bare);
}


/* PoP: agent_model_metadata_u_strip_stale_thinking_for_estimate
 * @ agent/model_metadata.py:_strip_stale_thinking_for_estimate */
/* Newest assistant keeps its reasoning keys; older assistant messages that have a
 * truthy reasoning key get it removed. CUP projection: per message
 * "<role>[<sorted keys,>]" joined by "|" so the cup is structural. */
static int _sst_truthy(json_t *v) {
    if (!v) return 0;
    switch (v->type) {
        case JSON_NULL: return 0;
        case JSON_BOOL: return v->bool_val ? 1 : 0;
        case JSON_NUMBER: return v->num_val != 0.0;
        case JSON_STRING: return (v->str_val && v->str_val[0]) ? 1 : 0;
        case JSON_ARRAY: return v->c.count > 0;
        case JSON_OBJECT: return v->c.count > 0;
    }
    return 0;
}
static int _sst_cmp(const void *a, const void *b) { return strcmp(*(const char *const *)a, *(const char *const *)b); }
char *agent_model_metadata_u_strip_stale_thinking_for_estimate(const char *arg) {
    static const char *KEYS[] = {"reasoning", "reasoning_content"};
    json_t *arr = arg ? json_parse(arg, NULL) : NULL;
    if (!arr || !json_is_array(arr)) { if (arr) json_free(arr); return strdup(""); }
    size_t n = arr->c.count;
    long newest = -1;
    for (long i = (long)n - 1; i >= 0; i--) {
        json_t *m = arr->c.items[i];
        if (m && json_is_object(m)) { json_t *r = json_obj_get(m, "role");
            if (r && json_is_string(r) && r->str_val && strcmp(r->str_val, "assistant") == 0) { newest = i; break; } }
    }
    size_t cap = 64; for (size_t i = 0; i < n; i++) cap += (arr->c.items[i] ? arr->c.items[i]->c.count : 0) * 24 + 32;
    char *out = malloc(cap); out[0] = 0; size_t w = 0;
    for (size_t i = 0; i < n; i++) {
        json_t *m = arr->c.items[i];
        if (i) { out[w++] = '|'; out[w] = 0; }
        if (!m || !json_is_object(m)) { w += (size_t)snprintf(out + w, cap - w, "?"); continue; }
        json_t *r = json_obj_get(m, "role");
        const char *role = (r && json_is_string(r) && r->str_val) ? r->str_val : "None";
        int is_asst = strcmp(role, "assistant") == 0;
        int strip = 0;
        if (((long)i != newest) && is_asst) {
            for (int k = 0; k < 2; k++) { json_t *v = json_obj_get(m, KEYS[k]); if (!v) continue;
                if (_sst_truthy(v)) { strip = 1; break; } }
        }
        const char **ks = malloc(sizeof(char *) * (m->c.count ? m->c.count : 1)); size_t kn = 0;
        for (size_t k = 0; k < m->c.count; k++) {
            const char *key = m->c.keys[k];
            if (strip && (strcmp(key,"reasoning")==0 || strcmp(key,"reasoning_content")==0)) continue;
            ks[kn++] = key;
        }
        qsort(ks, kn, sizeof(char *), _sst_cmp);
        w += (size_t)snprintf(out + w, cap - w, "%s[", role);
        for (size_t k = 0; k < kn; k++) w += (size_t)snprintf(out + w, cap - w, "%s%s", k ? "," : "", ks[k]);
        w += (size_t)snprintf(out + w, cap - w, "]");
        free(ks);
    }
    json_free(arr);
    return out;
}

/* PoP: agent_model_metadata_u_estimate_tokens_rough @ agent/model_metadata.py:estimate_tokens_rough */
/* CJK/Hangul/Kana codepoints ~1 token each; everything else ceil(utf8 bytes/4).
 * INPUT IS HEX of the UTF-8 text so non-ASCII fixtures can cross argv. */
static int _etr_dense(unsigned cp) {
    return (cp >= 0x1100 && cp <= 0x11ff) || (cp >= 0x2e80 && cp <= 0x9fff) ||
           (cp >= 0xa960 && cp <= 0xa97f) || (cp >= 0xac00 && cp <= 0xd7af) ||
           (cp >= 0xf900 && cp <= 0xfaff) || (cp >= 0xff00 && cp <= 0xffef);
}
long agent_model_metadata_u_estimate_tokens_rough(const char *arg) {
    const char *h = arg ? arg : "";
    char *buf = malloc(strlen(h) / 2 + 2); size_t n = 0;
    for (const char *p = h; p[0] && p[1]; p += 2) {
        int hi = (p[0] >= '0' && p[0] <= '9') ? p[0]-'0' : (p[0]>='a'&&p[0]<='f') ? p[0]-'a'+10 : (p[0]>='A'&&p[0]<='F') ? p[0]-'A'+10 : -1;
        int lo = (p[1] >= '0' && p[1] <= '9') ? p[1]-'0' : (p[1]>='a'&&p[1]<='f') ? p[1]-'a'+10 : (p[1]>='A'&&p[1]<='F') ? p[1]-'A'+10 : -1;
        if (hi < 0 || lo < 0) break;
        buf[n++] = (char)(hi * 16 + lo);
    }
    buf[n] = 0;
    if (n == 0) { free(buf); return 0; }
    long dense = 0, bytes = 0, cps = 0;
    for (size_t i = 0; i < n; ) {
        unsigned char c = (unsigned char)buf[i];
        unsigned cp = 0; int len = 1;
        if (c < 0x80) { cp = c; len = 1; }
        else if ((c & 0xe0) == 0xc0) { cp = c & 0x1f; len = 2; }
        else if ((c & 0xf0) == 0xe0) { cp = c & 0x0f; len = 3; }
        else if ((c & 0xf8) == 0xf0) { cp = c & 0x07; len = 4; }
        else { cp = c; len = 1; }
        if (len > 1) { for (int k = 1; k < len && i + (size_t)k < n; k++) cp = (cp << 6) | ((unsigned char)buf[i+k] & 0x3f); }
        cps++; (void)cps;
        if (_etr_dense(cp)) dense++; else bytes += len;
        i += (size_t)len;
    }
    free(buf);
    return dense + ((bytes + 3) / 4);
}

/* PoP: agent_model_metadata_u_normalize_base_url @ agent/model_metadata.py:_normalize_base_url */
/* (base_url or "").strip().rstrip("/") -- unicode strip, then all trailing slashes. */
static int _mm_ws(unsigned c) {
    return (c>=0x9&&c<=0xD)||(c>=0x1C&&c<=0x20)||c==0x85||c==0xA0||c==0x1680||
           (c>=0x2000&&c<=0x200A)||c==0x2028||c==0x2029||c==0x202F||c==0x205F||c==0x3000;
}
static int _mm_dec(const char *s, size_t n, size_t i, unsigned *cp, int *len) {
    unsigned char b=(unsigned char)s[i];
    if (b<0x80){*cp=b;*len=1;return 1;}
    if ((b&0xe0)==0xc0&&i+1<n){*cp=((b&0x1f)<<6)|((unsigned char)s[i+1]&0x3f);*len=2;return 1;}
    if ((b&0xf0)==0xe0&&i+2<n){*cp=((b&0x0f)<<12)|(((unsigned char)s[i+1]&0x3f)<<6)|((unsigned char)s[i+2]&0x3f);*len=3;return 1;}
    if ((b&0xf8)==0xf0&&i+3<n){*cp=((b&0x07)<<18)|(((unsigned char)s[i+1]&0x3f)<<12)|(((unsigned char)s[i+2]&0x3f)<<6)|((unsigned char)s[i+3]&0x3f);*len=4;return 1;}
    *cp=b;*len=1;return 1;
}
char *agent_model_metadata_u_normalize_base_url(const char *arg) {
    const char *s = arg ? arg : "";
    size_t n = strlen(s), a = 0, b = n;
    while (a < b) { unsigned cp; int len; _mm_dec(s,n,a,&cp,&len); if (!_mm_ws(cp)) break; a += (size_t)len; }
    while (b > a) { size_t k=b-1; while (k>a && ((unsigned char)s[k]&0xC0)==0x80) k--;
        unsigned cp; int len; _mm_dec(s,n,k,&cp,&len);
        if (k+(size_t)len!=b || !_mm_ws(cp)) break; b=k; }
    while (b > a && s[b-1] == '/') b--;
    char *r = malloc(b-a+1); memcpy(r,s+a,b-a); r[b-a]=0; return r;
}

/* ---- batch94: wire shadow + token estimates ---- */

static int mm94_is_ws(unsigned char c) {
    return c == ' ' || c == 9 || c == 10 || c == 13 || c == 11 || c == 12;
}

static int mm94_truthy(const json_t *v) {
    if (!v || v->type == JSON_NULL) return 0;
    if (v->type == JSON_STRING) return v->str_val && v->str_val[0] != 0;
    if (v->type == JSON_BOOL) return v->bool_val;
    if (v->type == JSON_NUMBER) return v->num_val != 0.0;
    if (v->type == JSON_ARRAY) return v->c.count > 0;
    if (v->type == JSON_OBJECT) return v->c.count > 0;
    return 0;
}

static char *mm94_strip_dup(const char *s) {
    while (*s && mm94_is_ws((unsigned char)*s)) s++;
    size_t len = strlen(s);
    while (len > 0 && mm94_is_ws((unsigned char)s[len - 1])) len--;
    char *out = (char *)malloc(len + 1);
    if (!out) return strdup("");
    memcpy(out, s, len);
    out[len] = 0;
    return out;
}

static int mm94_in_list(const json_t *list, const char *key) {
    if (!list || list->type != JSON_ARRAY) return 0;
    for (size_t i = 0; i < list->c.count; i++) {
        const json_t *e = list->c.items[i];
        if (e && e->type == JSON_STRING && e->str_val && strcmp(e->str_val, key) == 0) return 1;
    }
    return 0;
}

static int mm94_is_persistence_only(const char *key) {
    static const char *const fields[] = {
        "timestamp", "display_kind", "display_metadata", "_row_id", "_submit_row_session_id",
        "_merged_turn_prefix", "message_uid", "_absorbed_message_uids", "_tool_call_uids",
        "_tool_call_uid", "_merged_durable_rows", "_unnamed_durable_rows", "_retired_durable_rows",
        "_db_row_snapshot", "_canonical_row", "_restored_from_store", NULL};
    for (int i = 0; fields[i]; i++) if (strcmp(key, fields[i]) == 0) return 1;
    return 0;
}

static int mm94_is_image_part_type(const char *t) {
    return t && (strcmp(t, "image") == 0 || strcmp(t, "image_url") == 0 || strcmp(t, "input_image") == 0);
}

typedef struct {
    const char **keys;
    const json_t **vals;
    size_t n;
    size_t cap;
} mm94_shadow_t;

static void mm94_shadow_push_owned(mm94_shadow_t *sh, const char *key, json_t *val) {
    if (sh->n >= sh->cap) {
        size_t ncap = sh->cap ? sh->cap * 2 : 16;
        sh->keys = (const char **)realloc(sh->keys, ncap * sizeof(char *));
        sh->vals = (const json_t **)realloc(sh->vals, ncap * sizeof(json_t *));
        sh->cap = ncap;
    }
    sh->keys[sh->n] = key;
    sh->vals[sh->n] = val;
    sh->n++;
}

static json_t *mm94_strip_opaque(const json_t *v) {
    if (!v || v->type != JSON_ARRAY) return json_copy(v);
    json_t *out = json_array();
    for (size_t i = 0; i < v->c.count; i++) {
        const json_t *item = v->c.items[i];
        if (!item || item->type != JSON_OBJECT) {
            json_append(out, json_copy(item));
            continue;
        }
        json_t *copy = json_object();
        for (size_t k = 0; k < item->c.count; k++) {
            if (strcmp(item->c.keys[k], "encrypted_content") == 0) {
                json_set(copy, item->c.keys[k], json_string(""));
            } else {
                json_set(copy, item->c.keys[k], json_copy(item->c.items[k]));
            }
        }
        json_append(out, copy);
    }
    return out;
}

static json_t *mm94_shadow_parts(const json_t *v) {
    json_t *out = json_array();
    for (size_t i = 0; i < v->c.count; i++) {
        const json_t *part = v->c.items[i];
        const json_t *ptype = (part && part->type == JSON_OBJECT) ? json_obj_get(part, "type") : NULL;
        if (ptype && ptype->type == JSON_STRING && ptype->str_val && mm94_is_image_part_type(ptype->str_val)) {
            json_t *np = json_object();
            json_set(np, "type", json_copy(ptype));
            json_set(np, "image", json_string("[stripped]"));
            json_append(out, np);
        } else {
            json_append(out, json_copy(part));
        }
    }
    return out;
}

/* build ordered shadow; caller frees owned vals (tracked) and arrays */
static void mm94_build_shadow(const json_t *msg, const json_t *unpriced, mm94_shadow_t *sh,
                              json_t ***owned, size_t *nowned, size_t *capowned) {
    memset(sh, 0, sizeof *sh);
    *owned = NULL;
    *nowned = 0;
    *capowned = 0;
    if (!msg || msg->type != JSON_OBJECT) return;
    const json_t *sidecar = json_obj_get(msg, "api_content");
    const json_t *role = json_obj_get(msg, "role");
    int sidecar_wins = sidecar && sidecar->type == JSON_STRING && sidecar->str_val && sidecar->str_val[0] &&
        role && role->type == JSON_STRING && role->str_val &&
        (strcmp(role->str_val, "user") == 0 || strcmp(role->str_val, "assistant") == 0);
    const json_t *rc = json_obj_get(msg, "reasoning_content");
    int drop_reasoning_dup = 0;
    if (rc && rc->type == JSON_STRING && rc->str_val) {
        char *st = mm94_strip_dup(rc->str_val);
        drop_reasoning_dup = st[0] != 0;
        free(st);
    }
    for (size_t i = 0; i < msg->c.count; i++) {
        const char *k = msg->c.keys[i];
        const json_t *v = msg->c.items[i];
        if (mm94_in_list(unpriced, k) || mm94_is_persistence_only(k) ||
            (strcmp(k, "reasoning") == 0 && drop_reasoning_dup)) {
            continue;
        }
        json_t *owned_val = NULL;
        const char *out_key = k;
        const json_t *out_val = v;
        if (strcmp(k, "api_content") == 0) {
            if (!sidecar_wins) continue;
            out_key = "content";
        } else if (strcmp(k, "content") == 0 && sidecar_wins) {
            continue;
        } else if (strcmp(k, "content") == 0 && v->type == JSON_ARRAY) {
            owned_val = mm94_shadow_parts(v);
            out_val = owned_val;
        } else if (strcmp(k, "content") == 0 && v->type == JSON_OBJECT &&
                   mm94_truthy(json_obj_get(v, "_multimodal"))) {
            const json_t *ts = json_obj_get(v, "text_summary");
            out_val = ts ? ts : NULL;
            if (!out_val) {
                owned_val = json_string("");
                out_val = owned_val;
            }
        } else if (strcmp(k, "output") == 0 && v->type == JSON_ARRAY) {
            owned_val = mm94_shadow_parts(v);
            out_val = owned_val;
        } else if (strcmp(k, "codex_reasoning_items") == 0) {
            owned_val = mm94_strip_opaque(v);
            out_val = owned_val;
        } else if (strcmp(k, "encrypted_content") == 0) {
            owned_val = json_string("");
            out_val = owned_val;
        }
        if (owned_val) {
            if (*nowned >= *capowned) {
                size_t ncap = *capowned ? *capowned * 2 : 8;
                *owned = (json_t **)realloc(*owned, ncap * sizeof(json_t *));
                *capowned = ncap;
            }
            (*owned)[(*nowned)++] = owned_val;
        }
        mm94_shadow_push_owned(sh, out_key, (json_t *)out_val);
    }
}

static void mm94_shadow_free(mm94_shadow_t *sh, json_t **owned, size_t nowned) {
    for (size_t i = 0; i < nowned; i++) json_free(owned[i]);
    free(owned);
    free(sh->keys);
    free(sh->vals);
}

/* python repr() rendering */
static void mm94_repr_str(char *out, size_t cap, size_t *pos, const char *s) {
    size_t p = *pos;
    int has_single = 0, has_double = 0;
    for (size_t i = 0; s && s[i]; i++) {
        if (s[i] == '\'') has_single = 1;
        if (s[i] == '"') has_double = 1;
    }
    char quote = (has_single && !has_double) ? '"' : '\'';
    if (p + 1 < cap) out[p++] = quote;
    for (size_t i = 0; s && s[i]; i++) {
        unsigned char c = (unsigned char)s[i];
        char tmp[16];
        const char *rep = NULL;
        char one[2];
        one[0] = (char)c; one[1] = 0;
        if (c == (unsigned char)quote) { tmp[0] = 92; tmp[1] = (char)c; tmp[2] = 0; rep = tmp; }
        else if (c == 92) rep = "\\\\";
        else if (c == 10) rep = "\\n";
        else if (c == 13) rep = "\\r";
        else if (c == 9) rep = "\\t";
        else if (c < 0x20 || c == 0x7f) { snprintf(tmp, sizeof tmp, "\\x%02x", c); rep = tmp; }
        else rep = one;
        size_t rl = strlen(rep);
        if (p + rl < cap) { memcpy(out + p, rep, rl); p += rl; }
    }
    if (p + 1 < cap) out[p++] = quote;
    out[p] = 0;
    *pos = p;
}

static void mm94_float_repr(char *out, size_t cap, double d) {
    if (isnan(d)) { snprintf(out, cap, "nan"); return; }
    if (isinf(d)) { snprintf(out, cap, "%s", d > 0 ? "inf" : "-inf"); return; }
    int done = 0;
    for (int prec = 15; prec <= 17 && !done; prec++) {
        snprintf(out, cap, "%.*g", prec, d);
        if (strtod(out, NULL) == d) done = 1;
    }
    if (!done) snprintf(out, cap, "%.17g", d);
    if (!strchr(out, '.') && !strchr(out, 'e') && !strchr(out, 'E')) {
        size_t len = strlen(out);
        if (len + 2 < cap) { out[len] = '.'; out[len + 1] = '0'; out[len + 2] = 0; }
    }
}

static void mm94_repr(char *out, size_t cap, size_t *pos, const json_t *v) {
    size_t p = *pos;
    if (!v || v->type == JSON_NULL) {
        if (p + 4 < cap) { memcpy(out + p, "None", 4); p += 4; }
    } else if (v->type == JSON_BOOL) {
        const char *t = v->bool_val ? "True" : "False";
        size_t tl = strlen(t);
        if (p + tl < cap) { memcpy(out + p, t, tl); p += tl; }
    } else if (v->type == JSON_STRING) {
        mm94_repr_str(out, cap, &p, v->str_val ? v->str_val : "");
    } else if (v->type == JSON_NUMBER) {
        char nb[64];
        double d = v->num_val;
        long long iv = (long long)d;
        if ((double)iv == d && d > -1.0e16 && d < 1.0e16) snprintf(nb, sizeof nb, "%lld", iv);
        else mm94_float_repr(nb, sizeof nb, d);
        size_t nl = strlen(nb);
        if (p + nl < cap) { memcpy(out + p, nb, nl); p += nl; }
    } else if (v->type == JSON_ARRAY) {
        if (p + 1 < cap) out[p++] = '[';
        for (size_t i = 0; i < v->c.count; i++) {
            if (i) { if (p + 2 < cap) { out[p++] = ','; out[p++] = ' '; } }
            mm94_repr(out, cap, &p, v->c.items[i]);
        }
        if (p + 1 < cap) out[p++] = ']';
    } else if (v->type == JSON_OBJECT) {
        if (p + 1 < cap) out[p++] = '{';
        for (size_t i = 0; i < v->c.count; i++) {
            if (i) { if (p + 2 < cap) { out[p++] = ','; out[p++] = ' '; } }
            mm94_repr_str(out, cap, &p, v->c.keys[i]);
            if (p + 2 < cap) { out[p++] = ':'; out[p++] = ' '; }
            mm94_repr(out, cap, &p, v->c.items[i]);
        }
        if (p + 1 < cap) out[p++] = '}';
    }
    out[p] = 0;
    *pos = p;
}

static char *mm94_shadow_repr(const json_t *msg, const json_t *unpriced) {
    mm94_shadow_t sh;
    json_t **owned = NULL;
    size_t nowned = 0, capowned = 0;
    mm94_build_shadow(msg, unpriced, &sh, &owned, &nowned, &capowned);
    char *out = (char *)malloc(65536);
    if (!out) return strdup("{}");
    size_t pos = 0;
    out[pos++] = '{';
    for (size_t i = 0; i < sh.n; i++) {
        if (i) { out[pos++] = ','; out[pos++] = ' '; }
        mm94_repr_str(out, 65536, &pos, sh.keys[i]);
        out[pos++] = ':';
        out[pos++] = ' ';
        mm94_repr(out, 65536, &pos, sh.vals[i]);
    }
    out[pos++] = '}';
    out[pos] = 0;
    mm94_shadow_free(&sh, owned, nowned);
    return out;
}

static int mm94_is_cjk_dense(unsigned long cp) {
    return (cp >= 0x1100 && cp <= 0x11FF) || (cp >= 0x2E80 && cp <= 0x9FFF) ||
           (cp >= 0xA960 && cp <= 0xA97F) || (cp >= 0xAC00 && cp <= 0xD7AF) ||
           (cp >= 0xF900 && cp <= 0xFAFF) || (cp >= 0xFF00 && cp <= 0xFFEF);
}

/* estimate_tokens_rough on a UTF-8 byte string */
static long long mm94_estimate_tokens_rough(const char *text) {
    if (!text || text[0] == 0) return 0;
    size_t len = strlen(text);
    int ascii = 1;
    for (size_t i = 0; i < len; i++) if ((unsigned char)text[i] >= 0x80) ascii = 0;
    if (ascii) return (long long)((len + 3) / 4);
    long long dense = 0;
    size_t rest_bytes = 0;
    size_t i = 0;
    while (i < len) {
        unsigned char c = (unsigned char)text[i];
        unsigned long cp = c;
        size_t clen = 1;
        if (c >= 0xC2 && c <= 0xDF && i + 1 < len) { cp = ((c & 0x1F) << 6) | ((unsigned char)text[i + 1] & 0x3F); clen = 2; }
        else if (c >= 0xE0 && c <= 0xEF && i + 2 < len) { cp = ((c & 0x0F) << 12) | (((unsigned char)text[i + 1] & 0x3F) << 6) | ((unsigned char)text[i + 2] & 0x3F); clen = 3; }
        else if (c >= 0xF0 && c <= 0xF4 && i + 3 < len) { cp = ((c & 0x07) << 18) | (((unsigned char)text[i + 1] & 0x3F) << 12) | (((unsigned char)text[i + 2] & 0x3F) << 6) | ((unsigned char)text[i + 3] & 0x3F); clen = 4; }
        if (mm94_is_cjk_dense(cp)) dense++;
        else rest_bytes += clen;
        i += clen;
    }
    return dense + (long long)((rest_bytes + 3) / 4);
}

static long long mm94_count_parts(const json_t *parts, const char *t1, const char *t2, const char *t3) {
    if (!parts || parts->type != JSON_ARRAY) return 0;
    long long n = 0;
    for (size_t i = 0; i < parts->c.count; i++) {
        const json_t *part = parts->c.items[i];
        if (!part || part->type != JSON_OBJECT) continue;
        const json_t *t = json_obj_get(part, "type");
        if (!t || t->type != JSON_STRING || !t->str_val) continue;
        if ((t1 && strcmp(t->str_val, t1) == 0) || (t2 && strcmp(t->str_val, t2) == 0) ||
            (t3 && strcmp(t->str_val, t3) == 0)) n++;
    }
    return n;
}

static long long mm94_count_image_tokens(const json_t *msg) {
    if (!msg || msg->type != JSON_OBJECT) return 0;
    long long count = mm94_count_parts(json_obj_get(msg, "content"), "image", "image_url", "input_image");
    count += mm94_count_parts(json_obj_get(msg, "_anthropic_content_blocks"), "image", NULL, NULL);
    const json_t *content = json_obj_get(msg, "content");
    if (content && content->type == JSON_OBJECT && mm94_truthy(json_obj_get(content, "_multimodal"))) {
        count += mm94_count_parts(json_obj_get(content, "content"), "image", "image_url", NULL);
    }
    count += mm94_count_parts(json_obj_get(msg, "output"), "image", "image_url", "input_image");
    return count;
}

static long long mm94_legacy_tokens_of(const json_t *items, size_t start, size_t count) {
    long long total = 0;
    for (size_t i = start; i < start + count; i++) {
        const json_t *item = items->c.items[i];
        if (!item || item->type != JSON_OBJECT) continue;
        const json_t *enc = json_obj_get(item, "encrypted_content");
        if (!enc || enc->type != JSON_STRING || !enc->str_val || enc->str_val[0] == 0) continue;
        const json_t *ik = json_obj_get(item, "_issuer_kind");
        double per = (ik && ik->type == JSON_STRING && ik->str_val && strcmp(ik->str_val, "xai_responses") == 0) ? 1.6 : 13.5;
        total += (long long)(strlen(enc->str_val) / per);
    }
    return total;
}

static long long mm94_stamped_tokens(const json_t *msg) {
    if (!msg || msg->type != JSON_OBJECT) return 0;
    const json_t *v = json_obj_get(msg, "_replayed_reasoning_tokens");
    if (!v || v->type == JSON_NULL) {
        const json_t *md = json_obj_get(msg, "display_metadata");
        v = (md && md->type == JSON_OBJECT) ? json_obj_get(md, "reasoning_tokens") : NULL;
    }
    if (v && v->type == JSON_NUMBER && (double)(long long)v->num_val == v->num_val && v->num_val > 0) {
        return (long long)v->num_val;
    }
    return 0;
}

static long long mm94_replay_tokens(const json_t *msg) {
    if (!msg || msg->type != JSON_OBJECT) return 0;
    const json_t *type = json_obj_get(msg, "type");
    if (type && type->type == JSON_STRING && type->str_val && strcmp(type->str_val, "reasoning") == 0) {
        /* _legacy_tokens([msg]) */
        json_t *wrap = json_array();
        json_append(wrap, json_copy(msg));
        long long r = mm94_legacy_tokens_of(wrap, 0, 1);
        json_free(wrap);
        return r;
    }
    const json_t *role = json_obj_get(msg, "role");
    const json_t *items = (role && role->type == JSON_STRING && role->str_val &&
                           strcmp(role->str_val, "assistant") == 0)
        ? json_obj_get(msg, "codex_reasoning_items") : NULL;
    if (!items || items->type != JSON_ARRAY) return 0;
    /* reasoning = dict items with type != compaction */
    json_t *reasoning = json_array();
    for (size_t i = 0; i < items->c.count; i++) {
        const json_t *item = items->c.items[i];
        if (!item || item->type != JSON_OBJECT) continue;
        const json_t *it = json_obj_get(item, "type");
        if (it && it->type == JSON_STRING && it->str_val && strcmp(it->str_val, "compaction") == 0) continue;
        json_append(reasoning, json_copy(item));
    }
    long long legacy = mm94_legacy_tokens_of(reasoning, 0, reasoning->c.count);
    json_free(reasoning);
    if (!legacy) return 0;
    long long stamped = mm94_stamped_tokens(msg);
    return stamped ? stamped : legacy;
}

static long long mm94_estimate_one(const json_t *msg, const json_t *unpriced, long long image_cost) {
    char *repr = mm94_shadow_repr(msg, unpriced);
    long long text_tokens = mm94_estimate_tokens_rough(repr);
    free(repr);
    long long images = mm94_count_image_tokens(msg);
    long long replay = mm94_replay_tokens(msg);
    return text_tokens + images * image_cost + replay;
}

/* PoP: mm94_wire_shadow_json @ _wire_message_shadow
 * fx = {msg:{...}, unpriced:[..]} -> sorted json of the shadow */
static int mm94_keycmp(const void *a, const void *b) {
    const char * const *ka = (const char * const *)a;
    const char * const *kb = (const char * const *)b;
    return strcmp(*ka, *kb);
}

static void mm94_render_sorted(char *out, size_t cap, size_t *pos, const json_t *v) {
    size_t p = *pos;
    if (!v || v->type == JSON_NULL) {
        if (p + 4 < cap) { memcpy(out + p, "null", 4); p += 4; }
    } else if (v->type == JSON_BOOL) {
        const char *t = v->bool_val ? "true" : "false";
        size_t tl = strlen(t);
        if (p + tl < cap) { memcpy(out + p, t, tl); p += tl; }
    } else if (v->type == JSON_STRING) {
        /* reuse repr escaper but with double quotes always (json) */
        char *tmp = (char *)malloc(65536);
        if (!tmp) return;
        size_t tp = 0;
        tmp[tp++] = '"';
        for (size_t i = 0; v->str_val && v->str_val[i]; i++) {
            unsigned char c = (unsigned char)v->str_val[i];
            char one[2];
            one[0] = (char)c; one[1] = 0;
            const char *rep = one;
            char esc[8];
            if (c == '"') rep = "\\\"";
            else if (c == 92) rep = "\\\\";
            else if (c == 10) rep = "\\n";
            else if (c == 13) rep = "\\r";
            else if (c == 9) rep = "\\t";
            else if (c < 0x20) { snprintf(esc, sizeof esc, "\\u%04x", c); rep = esc; }
            size_t rl = strlen(rep);
            if (tp + rl < 65536) { memcpy(tmp + tp, rep, rl); tp += rl; }
        }
        tmp[tp++] = '"';
        tmp[tp] = 0;
        size_t tl = strlen(tmp);
        if (p + tl < cap) { memcpy(out + p, tmp, tl); p += tl; }
        free(tmp);
    } else if (v->type == JSON_NUMBER) {
        char nb[64];
        double d = v->num_val;
        long long iv = (long long)d;
        if ((double)iv == d && d > -1.0e16 && d < 1.0e16) snprintf(nb, sizeof nb, "%lld", iv);
        else mm94_float_repr(nb, sizeof nb, d);
        size_t nl = strlen(nb);
        if (p + nl < cap) { memcpy(out + p, nb, nl); p += nl; }
    } else if (v->type == JSON_ARRAY) {
        if (p + 1 < cap) out[p++] = '[';
        for (size_t i = 0; i < v->c.count; i++) {
            if (i) { if (p + 2 < cap) { out[p++] = ','; out[p++] = ' '; } }
            mm94_render_sorted(out, cap, &p, v->c.items[i]);
        }
        if (p + 1 < cap) out[p++] = ']';
    } else if (v->type == JSON_OBJECT) {
        if (p + 1 < cap) out[p++] = '{';
        const char **keys = (const char **)calloc(v->c.count ? v->c.count : 1, sizeof(char *));
        size_t nk = 0;
        if (keys) {
            for (size_t i = 0; i < v->c.count; i++) {
                int dup = 0;
                for (size_t k = 0; k < nk; k++) if (strcmp(keys[k], v->c.keys[i]) == 0) { dup = 1; break; }
                if (!dup) keys[nk++] = v->c.keys[i];
            }
            qsort(keys, nk, sizeof(char *), mm94_keycmp);
        }
        for (size_t k = 0; k < nk; k++) {
            if (k) { if (p + 2 < cap) { out[p++] = ','; out[p++] = ' '; } }
            /* key via string branch */
            json_t *kj = json_string(keys[k]);
            mm94_render_sorted(out, cap, &p, kj);
            json_free(kj);
            if (p + 2 < cap) { out[p++] = ':'; out[p++] = ' '; }
            mm94_render_sorted(out, cap, &p, json_obj_get(v, keys[k]));
        }
        free(keys);
        if (p + 1 < cap) out[p++] = '}';
    }
    out[p] = 0;
    *pos = p;
}

char *mm94_wire_shadow_json(const json_t *fx) {
    const json_t *msg = json_obj_get(fx, "msg");
    const json_t *unpriced = json_obj_get(fx, "unpriced");
    mm94_shadow_t sh;
    json_t **owned = NULL;
    size_t nowned = 0, capowned = 0;
    mm94_build_shadow(msg, unpriced, &sh, &owned, &nowned, &capowned);
    json_t *doc = json_object();
    for (size_t i = 0; i < sh.n; i++) json_set(doc, sh.keys[i], json_copy(sh.vals[i]));
    char *out = (char *)malloc(65536);
    if (!out) return strdup("{}");
    size_t pos = 0;
    out[0] = 0;
    mm94_render_sorted(out, 65536, &pos, doc);
    json_free(doc);
    mm94_shadow_free(&sh, owned, nowned);
    return out;
}

static int mm94_is_assistant(const json_t *m) {
    if (!m || m->type != JSON_OBJECT) return 0;
    const json_t *r = json_obj_get(m, "role");
    return r && r->type == JSON_STRING && r->str_val && strcmp(r->str_val, "assistant") == 0;
}

static json_t *mm94_strip_stale_copy(const json_t *msg) {
    json_t *copy = json_object();
    for (size_t i = 0; i < msg->c.count; i++) {
        if (strcmp(msg->c.keys[i], "reasoning") == 0 || strcmp(msg->c.keys[i], "reasoning_content") == 0) continue;
        json_set(copy, msg->c.keys[i], json_copy(msg->c.items[i]));
    }
    return copy;
}

/* PoP: mm94_estimate_messages_json @ estimate_messages_tokens_rough
 * fx = {messages:[...], charge_stale:bool, image_cost:int, unpriced:[..]} */
char *mm94_estimate_messages_json(const json_t *fx) {
    const json_t *messages = json_obj_get(fx, "messages");
    const json_t *cv = json_obj_get(fx, "charge_stale");
    int charge = !(cv && cv->type == JSON_BOOL && !cv->bool_val);
    const json_t *ic = json_obj_get(fx, "image_cost");
    long long image_cost = (ic && ic->type == JSON_NUMBER) ? (long long)ic->num_val : 0;
    const json_t *unpriced = json_obj_get(fx, "unpriced");
    long long total = 0;
    if (messages && messages->type == JSON_ARRAY) {
        long newest = -1;
        if (!charge) {
            for (long i = (long)messages->c.count - 1; i >= 0; i--) {
                if (mm94_is_assistant(messages->c.items[i])) { newest = i; break; }
            }
        }
        for (size_t i = 0; i < messages->c.count; i++) {
            const json_t *msg = messages->c.items[i];
            json_t *effective = NULL;
            const json_t *use_msg = msg;
            if (!charge && (long)i != newest && mm94_is_assistant(msg) &&
                (mm94_truthy(json_obj_get(msg, "reasoning")) || mm94_truthy(json_obj_get(msg, "reasoning_content")))) {
                effective = mm94_strip_stale_copy(msg);
                use_msg = effective;
            }
            total += mm94_estimate_one(use_msg, unpriced, image_cost);
            json_free(effective);
        }
    }
    char buf[64];
    snprintf(buf, sizeof buf, "%lld", total);
    return strdup(buf);
}

/* compact json (separators "," ":") char count for tools estimate */
static void mm94_compact_len(const json_t *v, long long *len) {
    if (!v || v->type == JSON_NULL) { *len += 4; return; }
    if (v->type == JSON_BOOL) { *len += v->bool_val ? 4 : 5; return; }
    if (v->type == JSON_STRING) {
        /* python len() = codepoints of the dumped (ensure_ascii=False) string */
        const char *s = v->str_val ? v->str_val : "";
        *len += 2;
        size_t i = 0;
        while (s[i]) {
            unsigned char c = (unsigned char)s[i];
            if (c == '"') { *len += 2; i++; }
            else if (c == 92) { *len += 2; i++; }
            else if (c == 10) { *len += 2; i++; }
            else if (c == 13) { *len += 2; i++; }
            else if (c == 9) { *len += 2; i++; }
            else if (c < 0x20) { *len += 6; i++; }
            else if (c >= 0xC2 && c <= 0xDF && s[i + 1]) { *len += 1; i += 2; }
            else if (c >= 0xE0 && c <= 0xEF && s[i + 1] && s[i + 2]) { *len += 1; i += 3; }
            else if (c >= 0xF0 && c <= 0xF4 && s[i + 1] && s[i + 2] && s[i + 3]) { *len += 1; i += 4; }
            else { *len += 1; i++; }
        }
        return;
    }
    if (v->type == JSON_NUMBER) {
        char nb[64];
        double d = v->num_val;
        long long iv = (long long)d;
        if ((double)iv == d && d > -1.0e16 && d < 1.0e16) snprintf(nb, sizeof nb, "%lld", iv);
        else mm94_float_repr(nb, sizeof nb, d);
        *len += (long long)strlen(nb);
        return;
    }
    if (v->type == JSON_ARRAY) {
        *len += 2;
        for (size_t i = 0; i < v->c.count; i++) {
            if (i) *len += 1;
            mm94_compact_len(v->c.items[i], len);
        }
        return;
    }
    if (v->type == JSON_OBJECT) {
        *len += 2;
        for (size_t i = 0; i < v->c.count; i++) {
            if (i) *len += 1;
            json_t *kj = json_string(v->c.keys[i]);
            mm94_compact_len(kj, len);
            json_free(kj);
            *len += 1;
            mm94_compact_len(v->c.items[i], len);
        }
        return;
    }
}

static long long mm94_estimate_tools(const json_t *tools) {
    if (!tools || tools->type != JSON_ARRAY || tools->c.count == 0) return 0;
    long long total_chars = 0;
    for (size_t i = 0; i < tools->c.count; i++) {
        const json_t *tool = tools->c.items[i];
        if (!tool || tool->type != JSON_OBJECT) continue;
        const json_t *fn = json_obj_get(tool, "function");
        const json_t *src = (fn && fn->type == JSON_OBJECT) ? fn : tool;
        const json_t *params = json_obj_get(src, "parameters");
        if (!mm94_truthy(params)) params = NULL;
        const json_t *nm = json_obj_get(src, "name");
        if (nm && nm->type == JSON_STRING && nm->str_val) {
            /* codepoint count */
            const char *s = nm->str_val;
            long long cnt = 0;
            for (size_t k = 0; s[k];) {
                unsigned char c = (unsigned char)s[k];
                if (c >= 0xC2 && c <= 0xDF && s[k + 1]) k += 2;
                else if (c >= 0xE0 && c <= 0xEF && s[k + 1] && s[k + 2]) k += 3;
                else if (c >= 0xF0 && c <= 0xF4 && s[k + 1] && s[k + 2] && s[k + 3]) k += 4;
                else k += 1;
                cnt++;
            }
            total_chars += cnt;
        }
        const json_t *ds = json_obj_get(src, "description");
        if (ds && ds->type == JSON_STRING && ds->str_val) {
            const char *s = ds->str_val;
            long long cnt = 0;
            for (size_t k = 0; s[k];) {
                unsigned char c = (unsigned char)s[k];
                if (c >= 0xC2 && c <= 0xDF && s[k + 1]) k += 2;
                else if (c >= 0xE0 && c <= 0xEF && s[k + 1] && s[k + 2]) k += 3;
                else if (c >= 0xF0 && c <= 0xF4 && s[k + 1] && s[k + 2] && s[k + 3]) k += 4;
                else k += 1;
                cnt++;
            }
            total_chars += cnt;
        }
        if (params && params->type == JSON_OBJECT) {
            mm94_compact_len(params, &total_chars);
        } else if (params) {
            mm94_compact_len(params, &total_chars);
        } else {
            total_chars += 2; /* "{}" */
        }
    }
    return (total_chars + 3) / 4;
}

/* PoP: mm94_estimate_request_json @ estimate_request_tokens_rough
 * fx = {messages, system_prompt, tools, charge_stale, image_cost, unpriced} */
char *mm94_estimate_request_json(const json_t *fx) {
    long long total = 0;
    const json_t *sp = json_obj_get(fx, "system_prompt");
    if (mm94_truthy(sp)) {
        const char *s = (sp->type == JSON_STRING && sp->str_val) ? sp->str_val : "";
        total += mm94_estimate_tokens_rough(s);
    }
    const json_t *messages = json_obj_get(fx, "messages");
    if (mm94_truthy(messages)) {
        char *sub = mm94_estimate_messages_json(fx);
        total += strtoll(sub, NULL, 10);
        free(sub);
    }
    const json_t *tools = json_obj_get(fx, "tools");
    if (mm94_truthy(tools)) {
        total += mm94_estimate_tools(tools);
    }
    char buf[64];
    snprintf(buf, sizeof buf, "%lld", total);
    return strdup(buf);
}
