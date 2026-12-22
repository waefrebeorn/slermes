/* port_billing_links.c — faithful C11 port of agent/billing_links.py
 *
 * Provider-agnostic billing/credit-recovery link resolution. Pure logic;
 * no IO, no network. The Python module exposes:
 *   - BillingBlock dataclass (provider, provider_label, model, billing_url,
 *     is_nous, message) + to_dict()
 *   - is_nous_inference_route(provider, base_url)
 *   - nous_billing_url()
 *   - resolve_provider_link(slug, base_url)
 *   - build_billing_block(provider, base_url, model, message)
 *
 * Reuse (no reimplementation):
 *   - url_host_matches()            (include/slermes_url_safety.h)
 *   - libjson (json_t, json_object, json_set, json_dumps)
 *
 * NOTE: is_nous_inference_route() in src/agent/conversation_loop.c is deliberately NOT reused --
 * it is the port of a DIFFERENT Python predicate (conversation_loop._is_nous_inference_route) that
 * matches one host more than this module's does.
 *
 * Opaque struct pattern: the definition of `struct billing_block` lives only
 * here; consumers use the accessors in billing_links.h.
 */

#include "billing_links.h"
#include <stddef.h>              /* size_t, needed before project headers */
#include "slermes_url_safety.h"   /* url_host_matches */
#include "slermes_json.h"         /* libjson: json_t, json_object, json_set, json_dumps */

#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <ctype.h>

/* Route test used by THIS module.
 *
 * It must NOT reuse conversation_loop.c's is_nous_inference_route(): that predicate is the port of
 * agent/conversation_loop._is_nous_inference_route, which accepts an EXTRA host
 * ("inference.nousresearch.com"). agent/billing_links.is_nous_inference_route only matches
 * "inference-api.nousresearch.com", so delegating made https://inference.nousresearch.com/v1 report
 * is_nous=true here while Python says false. Differential evidence: oracle_billing_links case
 * is_nous_bare_vs_api_host. */
static bool bl_is_nous_route(const char *provider, const char *base_url);
static bool bl_host_matches(const char *url, const char *host);

/* Single source of truth: internal slug(s) + base_url host(s) -> billing page.
 * Curated "add credits / manage billing" landing pages. Hosts back the
 * OpenAI-compatible fallback where the slug is a generic bucket but base_url
 * reveals the real upstream. An unknown provider degrades to a readable label
 * with no invented URL. Order matters only for the host-scan fallback. */
typedef struct {
    const char *label;
    const char *url;
    const char *const *slugs;
    int        n_slugs;
    const char *const *hosts;
    int        n_hosts;
} _provider_t;

/* Slug tables (NULL-terminated arrays of string literals). */
static const char *k_openai_slugs[]  = {"openai", NULL};
static const char *k_openai_hosts[]  = {"api.openai.com", NULL};
static const char *k_anthropic_slugs[] = {"anthropic", NULL};
static const char *k_anthropic_hosts[] = {"api.anthropic.com", NULL};
static const char *k_openrouter_slugs[] = {"openrouter", NULL};
static const char *k_openrouter_hosts[] = {"openrouter.ai", NULL};
static const char *k_xai_slugs[] = {"xai", "xai-oauth", NULL};
static const char *k_xai_hosts[] = {"api.x.ai", NULL};
static const char *k_deepseek_slugs[] = {"deepseek", NULL};
static const char *k_deepseek_hosts[] = {"api.deepseek.com", NULL};
static const char *k_groq_slugs[] = {"groq", NULL};
static const char *k_groq_hosts[] = {"api.groq.com", NULL};
static const char *k_mistral_slugs[] = {"mistral", NULL};
static const char *k_mistral_hosts[] = {"api.mistral.ai", NULL};
static const char *k_together_slugs[] = {"together", NULL};
static const char *k_together_hosts[] = {"api.together.ai", "api.together.xyz", NULL};
static const char *k_fireworks_slugs[] = {"fireworks", NULL};
static const char *k_fireworks_hosts[] = {"fireworks.ai", NULL};
static const char *k_perplexity_slugs[] = {"perplexity", NULL};
static const char *k_perplexity_hosts[] = {"perplexity.ai", NULL};
static const char *k_google_slugs[] = {"google", "gemini", NULL};
static const char *k_google_hosts[] = {"generativelanguage.googleapis.com", NULL};
static const char *k_cohere_slugs[] = {"cohere", NULL};
static const char *k_cohere_hosts[] = {NULL};   /* no host fallback */
static const char *k_moonshot_slugs[] = {"moonshot", NULL};
static const char *k_moonshot_hosts[] = {NULL};
static const char *k_nvidia_slugs[] = {"nvidia", NULL};
static const char *k_nvidia_hosts[] = {NULL};

static const _provider_t _PROVIDERS[] = {
    {"OpenAI",        "https://platform.openai.com/settings/organization/billing",        k_openai_slugs,    2, k_openai_hosts,    1},
    {"Anthropic",     "https://console.anthropic.com/settings/billing",                  k_anthropic_slugs, 2, k_anthropic_hosts, 1},
    {"OpenRouter",    "https://openrouter.ai/settings/credits",                          k_openrouter_slugs, 2, k_openrouter_hosts, 1},
    {"xAI",           "https://console.x.ai/team/default/billing",                       k_xai_slugs,        3, k_xai_hosts,        1},
    {"DeepSeek",      "https://platform.deepseek.com/top_up",                            k_deepseek_slugs,   2, k_deepseek_hosts,  1},
    {"Groq",          "https://console.groq.com/settings/billing",                      k_groq_slugs,       2, k_groq_hosts,       1},
    {"Mistral",       "https://console.mistral.ai/billing",                             k_mistral_slugs,    2, k_mistral_hosts,   1},
    {"Together AI",   "https://api.together.ai/settings/billing",                       k_together_slugs,   2, k_together_hosts,  2},
    {"Fireworks AI",  "https://fireworks.ai/account/billing",                           k_fireworks_slugs,  2, k_fireworks_hosts, 1},
    {"Perplexity",    "https://www.perplexity.ai/settings/api",                         k_perplexity_slugs, 2, k_perplexity_hosts, 1},
    {"Google AI",     "https://aistudio.google.com/app/billing",                        k_google_slugs,     3, k_google_hosts,    1},
    {"Cohere",        "https://dashboard.cohere.com/billing",                           k_cohere_slugs,     2, k_cohere_hosts,    0},
    {"Moonshot AI",   "https://platform.moonshot.ai/console/pay",                       k_moonshot_slugs,   2, k_moonshot_hosts,  0},
    {"NVIDIA",        "https://build.nvidia.com/settings/billing",                      k_nvidia_slugs,     2, k_nvidia_hosts,    0},
};
static const int _N_PROVIDERS = (int)(sizeof(_PROVIDERS) / sizeof(_PROVIDERS[0]));

/* Opaque struct definition (hidden from consumers). */
struct billing_block {
    char *provider;
    char *provider_label;
    char *model;
    char *billing_url;   /* may be NULL -> stored as "" */
    bool  is_nous;
    char *message;
};

/* Faithful port of the upstream/agent/billing_links.py */

/* PoP: nous_billing_url @ agent/billing_links.py:_nous_billing_url */
/* Best-effort Nous portal billing URL (text-surface fallback; Nous prefers
 * the in-app flow). Nous_portal_billing_url is not yet ported, so we fall back
 * to the canonical portal URL exactly as the Python try/except does. */
static const char *nous_billing_url(void) {
    /* In Python this delegates to slermes_cli.nous_account.nous_portal_billing_url(None)
     * and falls back to the literal on any exception. The C port reuses the same
     * fallback literal; the in-app flow is preferred by surfaces anyway. */
    return "https://portal.nousresearch.com/billing";
}

/* PoP: out_url @ agent/billing_links.py:_resolve_provider_link */
/* Resolve (label, url): exact slug -> base_url host -> readable-label fallback.
 * Caller must free *out_label and *out_url (strdup'd). url may be NULL. */
static void resolve_provider_link(const char *slug, const char *base_url,
                                   char **out_label, char **out_url) {
    if (out_label) *out_label = NULL;
    if (out_url)   *out_url   = NULL;

    if (slug && *slug) {
        for (int i = 0; i < _N_PROVIDERS; i++) {
            const _provider_t *p = &_PROVIDERS[i];
            for (int s = 0; s < p->n_slugs; s++) {
                if (p->slugs[s] && strcmp(p->slugs[s], slug) == 0) {
                    if (out_label) *out_label = strdup(p->label);
                    if (out_url)   *out_url   = strdup(p->url);
                    return;
                }
            }
        }
    }

    if (base_url && *base_url) {
        for (int i = 0; i < _N_PROVIDERS; i++) {
            const _provider_t *p = &_PROVIDERS[i];
            for (int h = 0; h < p->n_hosts; h++) {
                if (p->hosts[h] && bl_host_matches(base_url, p->hosts[h])) {
                    if (out_label) *out_label = strdup(p->label);
                    if (out_url)   *out_url   = strdup(p->url);
                    return;
                }
            }
        }
    }

    /* Degrade to a readable label with no invented URL. Mirror Python's
     * slug.replace("_"," ").replace("-"," ").strip().title().
     *
     * str.title() capitalises a letter that FOLLOWS A NON-ALPHA character and lowercases every other
     * letter -- not "after a space". The old cap_next-on-space-only rule rendered slug "gpt-4o" as
     * "Gpt 4o" where Python gives "Gpt 4O" (the '-' -> ' ' replacement made '4' a word start). */
    char buf[256];
    int pos = 0;
    bool cap_next = true;
    for (const char *c = slug ? slug : ""; *c && pos < (int)sizeof(buf) - 1; c++) {
        unsigned char ch = (unsigned char)*c;
        if (ch == '_' || ch == '-') { buf[pos++] = ' '; cap_next = true; }
        else if (isalpha(ch)) {
            buf[pos++] = (char)(cap_next ? toupper(ch) : tolower(ch));
            cap_next = false;
        } else { buf[pos++] = (char)ch; cap_next = true; }
    }
    buf[pos] = '\0';
    char *label = strdup(buf[0] ? buf : "your provider");
    if (out_label) *out_label = label;
    if (out_url)   *out_url   = NULL;
}

/* PoP: billing_block_build @ agent/billing_links.py:build_billing_block */
billing_block_t *billing_block_build(const char *provider,
                                     const char *base_url,
                                     const char *model,
                                     const char *message) {
    billing_block_t *b = calloc(1, sizeof(*b));
    if (!b) return NULL;

    const char *prov = provider ? provider : "";
    const char *mdl  = model ? model : "";
    const char *msg  = message ? message : "";

    /* slug = strip/lower of provider (mirrors Python (provider or '').strip().lower()).
     * Edge whitespace only: the old "drop every ' ' byte" loop also deleted INTERIOR spaces, so
     * provider "open ai" collapsed to "openai" and hit the OpenAI slug table (label "OpenAI" + a
     * billing URL) where Python keeps slug "open ai" and falls through to the readable label
     * "Open Ai" with billing_url None. */
    char slug[256];
    {
        const char *p = prov;
        while (*p && isspace((unsigned char)*p)) p++;
        const char *e = p + strlen(p);
        while (e > p && isspace((unsigned char)e[-1])) e--;
        int o = 0;
        for (const char *c = p; c < e && o < (int)sizeof(slug) - 1; c++)
            slug[o++] = (char)tolower((unsigned char)*c);
        slug[o] = '\0';
    }

    /* Only the Nous branch substitutes "nous" for an empty slug (Python: slug or "nous"); the
     * third-party branch keeps "" so BillingBlock.provider matches Python exactly. The shared
     * assignment used to force "nous" for every empty provider, so a custom provider with no
     * name reported provider="nous", is_nous=false -- a state Python can never produce. */
    b->provider = strdup(bl_is_nous_route(prov, base_url) ? (slug[0] ? slug : "nous") : slug);
    /* Python: model = (model or "").strip() -- edge whitespace only, message passes through
     * unchanged. Copying model verbatim left " gpt-4o " in BillingBlock.model where Python had
     * "gpt-4o" (the stripped model is what every surface echoes back to the user). */
    {
        const char *mp = mdl;
        while (*mp && isspace((unsigned char)*mp)) mp++;
        const char *me = mp + strlen(mp);
        while (me > mp && isspace((unsigned char)me[-1])) me--;
        char *mcopy = malloc((size_t)(me - mp) + 1);
        if (mcopy) { memcpy(mcopy, mp, (size_t)(me - mp)); mcopy[me - mp] = '\0'; }
        b->model = mcopy ? mcopy : strdup(mdl);
    }
    b->message  = strdup(msg);

    if (bl_is_nous_route(prov, base_url)) {
        b->provider_label = strdup("Nous Portal");
        b->billing_url    = strdup(nous_billing_url());
        b->is_nous        = true;
    } else {
        char *lbl = NULL, *url = NULL;
        resolve_provider_link(slug, base_url ? base_url : "", &lbl, &url);
        b->provider_label = lbl ? lbl : strdup("your provider");
        b->billing_url    = url;   /* may be NULL -> JSON null (matches Python None) */
        b->is_nous        = false;
    }
    return b;
}

void billing_block_free(billing_block_t *b) {
    if (!b) return;
    free(b->provider);
    free(b->provider_label);
    free(b->model);
    free(b->billing_url);
    free(b->message);
    free(b);
}

const char *billing_block_provider(const billing_block_t *b)      { return b ? b->provider : ""; }
const char *billing_block_provider_label(const billing_block_t *b){ return b ? b->provider_label : ""; }
const char *billing_block_model(const billing_block_t *b)         { return b ? b->model : ""; }
const char *billing_block_billing_url(const billing_block_t *b)   { return b ? (b->billing_url ? b->billing_url : "") : ""; }
bool         billing_block_is_nous(const billing_block_t *b)      { return b ? b->is_nous : false; }
const char *billing_block_message(const billing_block_t *b)       { return b ? b->message : ""; }

/* Host match with Python's tolerance: utils.urls.base_url_host_matches() strips the URL and accepts
 * a BARE host[:port][/path] (its _parse_base_url prefixes "//" when no scheme is present), so
 * "api.openai.com/v1" and " inference-api.nousresearch.com " both match. url_host_matches() wants a
 * scheme, so every bare host read as "no match" here. */
static bool bl_host_matches(const char *url, const char *host) {
    if (!url || !url[0]) return false;
    const char *p = url;
    while (*p && isspace((unsigned char)*p)) p++;
    size_t n = strlen(p);
    while (n > 0 && isspace((unsigned char)p[n - 1])) n--;
    if (n == 0 || n >= 1000) return false;
    char buf[1024];
    memcpy(buf, p, n);
    buf[n] = '\0';
    if (!strstr(buf, "://")) {
        char tmp[1024];
        int wrote = snprintf(tmp, sizeof(tmp), "https://%s", buf);
        if (wrote < 0 || (size_t)wrote >= sizeof(tmp)) return false;
        memcpy(buf, tmp, (size_t)wrote + 1);
    }
    return url_host_matches(buf, host);
}

/* PoP: is_nous_inference_route @ agent/billing_links.py:is_nous_inference_route */
/* provider.strip().lower() == "nous"  OR  host(base_url) is inference-api.nousresearch.com.
 * Mirrors the Python body exactly, including the ONE host it names. */
static bool bl_is_nous_route(const char *provider, const char *base_url) {
    const char *p = provider ? provider : "";
    while (*p && isspace((unsigned char)*p)) p++;
    const char *e = p + strlen(p);
    while (e > p && isspace((unsigned char)e[-1])) e--;
    size_t n = (size_t)(e - p);
    if (n == 4 && tolower((unsigned char)p[0]) == 'n' && tolower((unsigned char)p[1]) == 'o'
             && tolower((unsigned char)p[2]) == 'u' && tolower((unsigned char)p[3]) == 's')
        return true;
    if (!base_url || !*base_url) return false;
    return bl_host_matches(base_url, "inference-api.nousresearch.com");
}

bool billing_links_is_nous_inference_route(const char *provider,
                                            const char *base_url) {
    return bl_is_nous_route(provider, base_url);
}

/* PoP: to_dict @ agent/billing_links.py:BillingBlock.to_dict */
/* Faithful to_dict(): returns the asdict() JSON via libjson. Caller frees. */
char *billing_block_to_json(const billing_block_t *b) {
    if (!b) return strdup("null");
    json_t *o = json_object();
    if (!o) return strdup("null");
    json_set(o, "provider",       json_string(b->provider ? b->provider : ""));
    json_set(o, "provider_label", json_string(b->provider_label ? b->provider_label : ""));
    json_set(o, "model",          json_string(b->model ? b->model : ""));
    json_set(o, "billing_url", b->billing_url ? json_string(b->billing_url) : json_null());
    json_set(o, "is_nous",        json_bool(b->is_nous));
    json_set(o, "message",        json_string(b->message ? b->message : ""));
    char *s = json_dumps(o, 0);
    json_free(o);
    return s ? s : strdup("{}");
}
