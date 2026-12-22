/*
 * auth_helpers.c — Pure auth/secret helpers (faithful C11 port of
 * slermes_cli/auth.py testable core). See auth_helpers.h.
 */

#include "auth_helpers.h"
#include "slermes_json.h"
#include "crypto.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <ctype.h>
#include <time.h>

/* ── placeholders ── */
static const char *PLACEHOLDERS[] = {
    "*", "**", "***", "changeme", "your_api_key", "your_api_key_here",
    "your-api-key", "placeholder", "example", "dummy", "null", "none", NULL
};

/*
 * PoP: auth_has_usable_secret @ slermes_cli/auth.py:has_usable_secret
 * auth_-prefixed alias (declared in include/auth_helpers.h) over the
 * canonical has_usable_secret definition in auth.c.
 */
bool auth_has_usable_secret(const char *value, int min_length)
{
    extern bool has_usable_secret(const char *value, int min_length);
    return has_usable_secret(value, min_length);
}

/* ── kimi base url ── */
/* PoP: auth_resolve_kimi_base_url @ slermes_cli/auth_zai_kimi.py:_resolve_kimi_base_url */
char *auth_resolve_kimi_base_url(const char *api_key, const char *default_url, const char *env_override) {
    if (env_override && env_override[0]) return strdup(env_override);
    if (!api_key || !api_key[0]) return strdup(default_url ? default_url : "");
    if (strncmp(api_key, "sk-kimi-", 8) == 0) return strdup("https://api.kimi.com/coding");
    return strdup(default_url ? default_url : "");
}

/* ── lmstudio base url ── */
/* PoP: auth_normalize_lmstudio_runtime_base_url @ slermes_cli/auth_zai_kimi.py:_normalize_lmstudio_runtime_base_url */
char *auth_normalize_lmstudio_runtime_base_url(const char *base_url) {
    char *root = strdup(base_url ? base_url : "");
    /* strip + rstrip '/' */
    char *p = root;
    while (*p==' '||*p=='\t') p++;
    size_t L = strlen(p);
    while (L>0 && (p[L-1]=='/'||p[L-1]==' '||p[L-1]=='\t')) p[--L]='\0';
    const char *suffixes[] = {"/api/v1", "/api", "/v1", NULL};
    for (int i=0; suffixes[i]; i++) {
        size_t sl = strlen(suffixes[i]);
        if (L >= sl && strcmp(p + L - sl, suffixes[i]) == 0) {
            p[L-sl]='\0'; L-=sl;
            while (L>0 && (p[L-1]=='/'||p[L-1]==' ')) p[--L]='\0';
            break;
        }
    }
    const char *base = (p[0]) ? p : "http://127.0.0.1:1234";
    size_t need = strlen(base) + 4;
    char *out = (char*)malloc(need);
    snprintf(out, need, "%s/v1", base);
    free(root);
    return out;
}

/* ── token fingerprint ── */
/* PoP: _token_fingerprint @ slermes_cli/auth_nous.py:_token_fingerprint */
char *_token_fingerprint(const char *token) {
    if (!token) return NULL;
    while (*token==' '||*token=='\t') token++;
    if (!token[0]) return NULL;
    unsigned char h[32];
    crypto_sha256((const unsigned char*)token, strlen(token), h);
    char *out = (char*)malloc(13);
    const char *hx="0123456789abcdef";
    for (int i=0;i<12;i++){ out[i]=hx[h[i]>>4]; out[i+1]=hx[h[i]&0xf]; }
    out[12]='\0';
    return out;
}

/* ── retry-after ── */
int auth_parse_retry_after(const char *raw_value) {
    if (!raw_value) return -1;
    while (*raw_value==' '||*raw_value=='\t') raw_value++;
    if (!raw_value[0]) return -1;
    char *end; long v = strtol(raw_value, &end, 10);
    if (end == raw_value) return -1;          /* not a number */
    if (*end && *end!=' ' && *end!='\t' && *end!='\r' && *end!='\n') return -1; /* garbage after */
    if (v < 0) return -1;
    return (int)v;
}

/* ── iso timestamp parse ── */
double auth_parse_iso_timestamp(const char *value) {
    if (!value || !*value) return -1;
    while (*value==' '||*value=='\t') value++;
    /* Space for the '+00:00' expansion: "2024-01-01T00:00:00Z" grows by five
     * bytes, and the old code wrote them PAST a strdup() of exactly strlen+1.
     * That is a five-byte heap overflow on every ISO timestamp ending in 'Z' --
     * i.e. every auth expiry this tree parses -- and it surfaced as
     * STATUS_HEAP_CORRUPTION (0xC0000374) at the next free(). */
    size_t L = strlen(value);
    char *buf = (char *)malloc(L + 8);
    if (!buf) return -1;
    memcpy(buf, value, L + 1);
    while (L>0 && (buf[L-1]==' '||buf[L-1]=='\t'||buf[L-1]=='\r'||buf[L-1]=='\n')) buf[--L]='\0';
    /* normalize trailing Z -> +00:00 */
    if (L>0 && buf[L-1]=='Z') snprintf(buf + L - 1, 7, "+00:00");
    /* parse: YYYY-MM-DDTHH:MM:SS[.fff][+HH:MM|-HH:MM|Z] */
    int Y,M,D,Hh,Mm,Ss=0; int tzsign=0, tzh=0, tzm=0;
    char sep;
    int n = sscanf(buf, "%d-%d-%d%c%d:%d:%d%c%d:%d", &Y,&M,&D,&sep,&Hh,&Mm,&Ss,&sep,&tzh,&tzm);
    free(buf);
    if (n < 7) return -1;
    /* crude epoch (UTC) computation */
    static const int days_in_mo[12]={31,28,31,30,31,30,31,31,30,31,30,31};
    long days = 0;
    for (int y=1970; y<Y; y++) days += (y%4==0 && (y%100!=0||y%400==0))?366:365;
    for (int m=1; m<M; m++) {
        days += days_in_mo[m-1];
        if (m==2 && (Y%4==0 && (Y%100!=0||Y%400==0))) days += 1;
    }
    days += (D-1);
    long secs = ((days*24L + Hh)*60L + Mm)*60L + Ss;
    /* apply tz offset (assume +00:00 if none parsed) */
    secs -= (long)tzsign * ((long)tzh*3600 + (long)tzm*60);
    return (double)secs;
}

/* PoP: _is_expiring @ slermes_cli/auth.py:_is_expiring */
bool _is_expiring(const char *expires_at_iso, int skew_seconds) {
    double exp = auth_parse_iso_timestamp(expires_at_iso);
    if (exp < 0) return true;
    return exp <= (time(NULL) + skew_seconds);
}

/* PoP: auth_coerce_ttl_seconds @ slermes_cli/auth.py:_coerce_ttl_seconds */
int auth_coerce_ttl_seconds(const char *expires_in) {
    if (!expires_in) return 0;
    char *end; long v = strtol(expires_in, &end, 10);
    if (end == expires_in) return 0;
    if (v < 0) return 0;
    return (int)v;
}

/* PoP: _optional_base_url @ slermes_cli/auth.py:_optional_base_url */
char *_optional_base_url(const char *value) {
    if (!value) return NULL;
    while (*value==' '||*value=='\t') value++;
    size_t L = strlen(value);
    while (L>0 && (value[L-1]=='/'||value[L-1]==' '||value[L-1]=='\t')) L--;
    if (L==0) return NULL;
    char *out = (char*)malloc(L+1);
    memcpy(out, value, L); out[L]='\0';
    return out;
}

/* ── scope parsing ── */
char **auth_scope_values(const char *raw_scope, int *out_count) {
    char **arr=NULL; int n=0, cap=0;
    if (raw_scope && *raw_scope) {
        char *copy = strdup(raw_scope);
        /* replace commas with spaces */
        for (char *c=copy; *c; c++) if (*c==',') *c=' ';
        char *tok = strtok(copy, " \t\r\n");
        while (tok) {
            while (*tok==' ') tok++;
            size_t tl=strlen(tok);
            while (tl>0 && (tok[tl-1]==' ')) tok[--tl]=0;
            if (tl>0) {
                arr=(char**)realloc(arr,(cap=n+1)*sizeof(char*));
                arr[n++]=strdup(tok);
            }
            tok = strtok(NULL, " \t\r\n");
        }
        free(copy);
    }
    *out_count=n; return arr;
}
void auth_free_scope(char **scopes, int n) {
    if (!scopes) return;
    for (int i=0;i<n;i++) free(scopes[i]);
    free(scopes);
}

/* ── base64url decode ── */
static int b64url_val(char c) {
    if (c>='A'&&c<='Z') return c-'A';
    if (c>='a'&&c<='z') return c-'a'+26;
    if (c>='0'&&c<='9') return c-'0'+52;
    if (c=='-') return 62;
    if (c=='_') return 63;
    return -1;
}
/* decode base64url (no padding required); returns malloc'd bytes, sets *out_len. NULL on error. */
static unsigned char *b64url_decode(const char *in, size_t *out_len) {
    size_t L = strlen(in);
    /* strip any existing padding, then pad to a multiple of 4 (URL-safe JWTs
       omit padding, but the decoder needs a length that maps to whole bytes). */
    while (L>0 && in[L-1]=='=') L--;
    size_t add = (4 - L % 4) % 4;
    size_t padded_len = L + add;
    char *pad = (char*)malloc(padded_len + 1);
    memcpy(pad, in, L);
    for (size_t i=L; i<padded_len; i++) pad[i]='=';
    pad[padded_len]='\0';
    /* standard base64 length: (groups*3) - trailing padding chars */
    size_t nbytes = (padded_len / 4) * 3 - add;
    unsigned char *out = (unsigned char*)malloc(nbytes ? nbytes : 1);
    size_t oi=0; int acc=0, cnt=0;
    for (size_t i=0;i<padded_len;i++) {
        int v = b64url_val(pad[i]);
        if (v<0) continue; /* '=' padding: contributes no bits */
        acc = (acc<<6)|v; cnt+=6;
        if (cnt>=8){ cnt-=8; out[oi++]=(unsigned char)((acc>>cnt)&0xFF); }
    }
    *out_len = oi;
    free(pad);
    return out;
}

/* minimal JSON: extract a string or number field value by key.
   Returns malloc'd string for strings, or the numeric text for numbers.
   free() the result. NULL if absent. */
static char *json_get_field(const char *json, const char *key, bool want_string) {
    char pat[128];
    snprintf(pat,sizeof(pat),"\"%s\"",key);
    const char *p = strstr(json, pat);
    if (!p) return NULL;
    p += strlen(pat);
    while (*p && (*p==' '||*p==':'||*p=='\t')) p++;
    if (want_string) {
        if (*p != '"') return NULL;
        p++;
        size_t cap=16, len=0; char *s=(char*)malloc(cap);
        while (*p && *p!='"') {
            char c=*p;
            if (c=='\\'){ p++; c=*p; switch(c){case 'n':c='\n';break;case 't':c='\t';break;case 'r':c='\r';break;default:break;} }
            s[len++]=c; p++;
            if (len+1>=cap){cap*=2;s=realloc(s,cap);}
        }
        s[len]='\0'; return s;
    } else {
        /* number (and possibly bool/null — treat as text) */
        const char *start=p;
        while (*p && *p!=',' && *p!='}' && *p!=' ' && *p!='\t' && *p!='\n' && *p!='\r') p++;
        size_t l=(size_t)(p-start);
        if (l==0) return NULL;
        char *s=(char*)malloc(l+1); memcpy(s,start,l); s[l]='\0';
        return s;
    }
}

char *auth_decode_jwt_payload(const char *token) {
    if (!token) return NULL;
    /* count dots */
    int dots=0; const char *d=token;
    while (*d) { if (*d=='.') dots++; d++; }
    if (dots != 2) return NULL;
    const char *p1 = strchr(token, '.');
    if (!p1) return NULL;
    const char *p2 = strchr(p1+1, '.');
    if (!p2) return NULL;
    size_t plen = (size_t)(p2 - (p1+1));
    char *payload = (char*)malloc(plen+1);
    memcpy(payload, p1+1, plen); payload[plen]='\0';
    size_t dec_len; unsigned char *dec = b64url_decode(payload, &dec_len);
    free(payload);
    if (!dec) return NULL;
    char *json = (char*)malloc(dec_len+1);
    memcpy(json, dec, dec_len); json[dec_len]='\0';
    free(dec);
    /* verify it parses as an object-ish (starts with '{') */
    const char *q=json; while(*q==' ') q++;
    if (*q!='{'){ free(json); return NULL; }
    return json;
}

char *auth_jwt_get_str(const char *payload_json, const char *key) {
    if (!payload_json) return NULL;
    return json_get_field(payload_json, key, true);
}
double auth_jwt_get_num(const char *payload_json, const char *key) {
    if (!payload_json) return -1;
    char *s = json_get_field(payload_json, key, false);
    if (!s) return -1;
    char *end; double v = strtod(s, &end);
    if (end==s){ free(s); return -1; }
    free(s);
    return v;
}

/* ── auth error ── */
auth_error_t *auth_error_new(const char *message, const char *provider, const char *code, bool relogin_required) {
    auth_error_t *e = (auth_error_t*)calloc(1,sizeof(auth_error_t));
    e->message = strdup(message?message:"");
    e->provider = strdup(provider?provider:"");
    e->code = strdup(code?code:"");
    e->relogin_required = relogin_required;
    return e;
}
void auth_error_free(auth_error_t *e) {
    if (!e) return;
    free(e->message); free(e->provider); free(e->code); free(e);
}

bool auth_is_rate_limited_error(const auth_error_t *e) {
    if (!e || !e->code) return false;
    /* Python: code in (CODEX_RATE_LIMITED_CODE, MODEL_RATE_LIMITED_CODE)
     * and not relogin_required. Model code was missing here. */
    return (strcmp(e->code, "codex_rate_limited") == 0 ||
            strcmp(e->code, "model_rate_limited") == 0) && !e->relogin_required;
}

char *auth_format_error(const auth_error_t *e) {
    if (!e) return strdup("");
    if (auth_is_rate_limited_error(e)) return strdup(e->message);
    char *base = strdup(e->message);
    if (e->relogin_required) {
        size_t need = strlen(base) + 64;
        char *out=(char*)malloc(need);
        snprintf(out, need, "%s Run `slermes model` to re-authenticate.", base);
        free(base); return out;
    }
    if (strcmp(e->code,"subscription_required")==0 ||
        strcmp(e->code,"insufficient_credits")==0 ||
        strcmp(e->code,"subscription_expired")==0 ||
        strcmp(e->code,"no_usable_credits")==0 ||
        strcmp(e->code,"account_missing")==0) {
        if (strcmp(e->provider,"nous")==0) {
            size_t need = strlen(base) + 80;
            char *out=(char*)malloc(need);
            snprintf(out, need, "%s (Nous entitlement: check your Nous Research subscription/credits.)", base);
            free(base); return out;
        }
        if (strcmp(e->code,"subscription_required")==0) {
            size_t need=strlen(base)+80; char *out=(char*)malloc(need);
            snprintf(out,need,"%s Please purchase/activate a subscription, then retry.",base); free(base); return out;
        }
        if (strcmp(e->code,"insufficient_credits")==0) {
            size_t need=strlen(base)+80; char *out=(char*)malloc(need);
            snprintf(out,need,"%s Top up/renew credits, then retry.",base); free(base); return out;
        }
    }
    return base;  /* fallback: message only */
}

/* ── nous invoke jwt status ── */
/* PoP: auth_nous_invoke_jwt_status @ slermes_cli/auth_nous.py:_nous_invoke_jwt_status */
char *auth_nous_invoke_jwt_status(const char *token, const char *scope, const char *expires_at, int min_ttl_seconds) {
    char *payload = auth_decode_jwt_payload(token);
    if (!payload) return strdup("access_token_not_jwt");
    int ns; char **sc = auth_scope_values(scope, &ns);
    int np; char **sp = auth_scope_values(auth_jwt_get_str(payload, "scope"), &np);
    int nc; char **cp = auth_scope_values(auth_jwt_get_str(payload, "scp"), &nc);
    bool has_scope=false;
    for (int i=0;i<ns;i++) if (strcmp(sc[i],AUTH_NOUS_INFERENCE_INVOKE_SCOPE)==0) has_scope=true;
    for (int i=0;i<np;i++) if (strcmp(sp[i],AUTH_NOUS_INFERENCE_INVOKE_SCOPE)==0) has_scope=true;
    for (int i=0;i<nc;i++) if (strcmp(cp[i],AUTH_NOUS_INFERENCE_INVOKE_SCOPE)==0) has_scope=true;
    auth_free_scope(sc,ns); auth_free_scope(sp,np); auth_free_scope(cp,nc);
    if (!has_scope) { free(payload); return strdup("missing_inference_invoke_scope"); }
    double exp = auth_jwt_get_num(payload, "exp");
    int skew = min_ttl_seconds>0?min_ttl_seconds:0;
    if (exp > 0) {
        if (exp <= (time(NULL) + skew)) { free(payload); return strdup("invoke_jwt_expiring"); }
        free(payload); return NULL;
    }
    if (_is_expiring(expires_at, skew)) { free(payload); return strdup("invoke_jwt_expiry_unknown_or_expiring"); }
    free(payload);
    return NULL;
}

/* ── Fixture-shaped JSON ports ─────────────────────────────────────── */

/* PoP: auth_coerce_ttl_seconds_json @ slermes_cli/auth.py:_coerce_ttl_seconds */
long auth_coerce_ttl_seconds_json(const json_t *v) {
    long out = 0;
    if (!v) return 0;
    if (v->type == JSON_BOOL) out = v->bool_val ? 1 : 0;
    else if (v->type == JSON_NUMBER) out = (long)v->num_val;
    else if (v->type == JSON_STRING && v->str_val) {
        const char *q = v->str_val;
        while (*q == ' ' || *q == '\t' || *q == '\n' || *q == '\r' || *q == 11 || *q == 12) q++;
        const char *e = q + strlen(q);
        while (e > q && (e[-1] == ' ' || e[-1] == '\t' || e[-1] == '\n' ||
                         e[-1] == '\r' || e[-1] == 11 || e[-1] == 12)) e--;
        char tmp[128];
        size_t tl = (size_t)(e - q);
        if (tl == 0 || tl >= sizeof(tmp)) return 0;
        memcpy(tmp, q, tl);
        tmp[tl] = '\0';
        /* Python int(): optional sign, digits with single underscores between */
        char clean[128];
        size_t ci = 0;
        bool bad = false;
        for (size_t i = 0; tmp[i]; i++) {
            if (tmp[i] == '_') {
                if (ci == 0 || (tmp[i-1] >= '0' && tmp[i-1] <= '9') == 0) bad = true;
                if (!(tmp[i+1] >= '0' && tmp[i+1] <= '9')) bad = true;
                continue;
            }
            clean[ci++] = tmp[i];
        }
        clean[ci] = '\0';
        if (bad || ci == 0) return 0;
        char *ep = NULL;
        long val = strtol(clean, &ep, 10);
        if (ep == clean || !ep || *ep) return 0;
        out = val;
    } else {
        return 0;
    }
    return out < 0 ? 0 : out;
}

/* PoP: auth_should_reset_json @ slermes_cli/auth.py:_should_reset_config_provider_on_logout */
/* fx = {"provider_id": str|null, "in_registry": bool, "config_provider": str|null} */
bool auth_should_reset_json(const json_t *fx) {
    const json_t *pv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "provider_id") : NULL;
    const char *pid = (pv && pv->type == JSON_STRING && pv->str_val) ? pv->str_val : "";
    char norm[256];
    size_t pos = 0;
    for (const char *q = pid; *q && pos + 1 < sizeof(norm); q++) {
        unsigned char c = (unsigned char)*q;
        if (pos == 0 && (c == ' ' || c == '\t' || c == '\n' || c == '\r')) continue;
        norm[pos++] = (char)((c >= 'A' && c <= 'Z') ? c + 32 : c);
    }
    while (pos > 0 && (norm[pos-1] == ' ' || norm[pos-1] == '\t' ||
                      norm[pos-1] == '\n' || norm[pos-1] == '\r')) pos--;
    norm[pos] = '\0';
    if (!fx || fx->type != JSON_OBJECT) return false;
    const json_t *ir = json_obj_get(fx, "in_registry");
    if (!ir || ir->type != JSON_BOOL || !ir->bool_val) return false;
    const json_t *cv = json_obj_get(fx, "config_provider");
    const char *cp = (cv && cv->type == JSON_STRING && cv->str_val) ? cv->str_val : NULL;
    return cp && strcmp(cp, norm) == 0;
}

/* ── Fixture-shaped auth ports (batch 24) ──────────────────────────── */

static void au_strip_into(const char *s, char *buf, size_t bufsz) {
    const char *q = s ? s : "";
    while (*q == ' ' || *q == '\t' || *q == '\n' || *q == '\r' ||
           *q == '\f' || *q == '\v') q++;
    size_t len = strlen(q);
    while (len > 0 && (q[len-1] == ' ' || q[len-1] == '\t' || q[len-1] == '\n' ||
                        q[len-1] == '\r' || q[len-1] == '\f' || q[len-1] == '\v')) len--;
    if (len >= bufsz) len = bufsz - 1;
    memcpy(buf, q, len);
    buf[len] = '\0';
}

static bool au_is_digit(char c) { return c >= '0' && c <= '9'; }

/* Python int() full-string strict-ish parse (ws/sign/underscores) → bool + value fits long */
static bool au_py_int_str(const char *s, long long *out) {
    const char *q = s;
    while (*q == ' ' || *q == '\t' || *q == '\n' || *q == '\r' ||
           *q == '\f' || *q == '\v') q++;
    size_t len = strlen(q);
    while (len > 0 && (q[len-1] == ' ' || q[len-1] == '\t' || q[len-1] == '\n' ||
                        q[len-1] == '\r' || q[len-1] == '\f' || q[len-1] == '\v')) len--;
    if (len == 0) return false;
    char clean[256];
    size_t ci = 0;
    bool bad = false;
    for (size_t i = 0; i < len; i++) {
        if (q[i] == '_') {
            if (i == 0 || !au_is_digit(q[i-1]) ||
                !(i + 1 < len && au_is_digit(q[i+1]))) bad = true;
            continue;
        }
        if (ci + 1 < sizeof(clean)) clean[ci++] = q[i];
    }
    clean[ci] = '\0';
    if (bad || ci == 0) return false;
    char *ep = NULL;
    long long v = strtoll(clean, &ep, 10);
    if (!ep || *ep != '\0' || ep == clean) return false;
    *out = v;
    return true;
}

/* Parse ISO timestamp subset → epoch (UTC when naive, per Python replace tzinfo=UTC).
 * Supports YYYY-MM-DD[ T]HH:MM[:SS[.ffffff]][Z|±HH:MM|±HHMM|±HH]. Returns bool. */
static bool au_parse_iso_ts(const char *input, double *out) {
    char buf[128];
    snprintf(buf, sizeof(buf), "%s", input ? input : "");
    size_t len = strlen(buf);
    /* strip */
    char tmp[128];
    au_strip_into(buf, tmp, sizeof(tmp));
    snprintf(buf, sizeof(buf), "%s", tmp);
    len = strlen(buf);
    if (len == 0) return false;
    if (buf[len - 1] == 'Z') {
        buf[len - 1] = '\0';
        len--;
        /* append +00:00 semantics: offset 0 */
        struct tm tmv;
        memset(&tmv, 0, sizeof(tmv));
        int Y, Mo, D, h = 0, mi = 0;
        double sec = 0;
        /* date only */
        if (sscanf(buf, "%d-%d-%dT%d:%d:%lf", &Y, &Mo, &D, &h, &mi, &sec) >= 3 ||
            sscanf(buf, "%d-%d-%d %d:%d:%lf", &Y, &Mo, &D, &h, &mi, &sec) >= 3 ||
            sscanf(buf, "%d-%d-%d", &Y, &Mo, &D) == 3) {
            tmv.tm_year = Y - 1900; tmv.tm_mon = Mo - 1; tmv.tm_mday = D;
            tmv.tm_hour = h; tmv.tm_min = mi; tmv.tm_sec = (int)sec;
            *out = (double)timegm(&tmv) + (sec - (double)(int)sec);
            return true;
        }
        return false;
    }
    /* offset suffix ±HH:MM / ±HHMM / ±HH at end */
    long offset_sec = 0;
    char core[128];
    snprintf(core, sizeof(core), "%s", buf);
    {
        size_t cl = strlen(core);
        /* find '+'/'-' after position 10 (date part) */
        for (size_t i = 10; i < cl; i++) {
            if (core[i] == '+' || core[i] == '-') {
                int sign = core[i] == '-' ? -1 : 1;
                const char *o = core + i + 1;
                int oh = 0, om = 0;
                bool ok = false;
                if (sscanf(o, "%d:%d", &oh, &om) == 2) ok = true;
                else if (strlen(o) == 4 && sscanf(o, "%2d%2d", &oh, &om) == 2) ok = true;
                else if (strlen(o) == 2 && sscanf(o, "%d", &oh) == 1) ok = true;
                if (ok) {
                    offset_sec = sign * (oh * 3600L + om * 60L);
                    core[i] = '\0';
                }
                break;
            }
        }
    }
    struct tm tmv;
    memset(&tmv, 0, sizeof(tmv));
    int Y, Mo, D, h = 0, mi = 0;
    double sec = 0;
    if (!(sscanf(core, "%d-%d-%dT%d:%d:%lf", &Y, &Mo, &D, &h, &mi, &sec) >= 3 ||
          sscanf(core, "%d-%d-%d %d:%d:%lf", &Y, &Mo, &D, &h, &mi, &sec) >= 3 ||
          sscanf(core, "%d-%d-%d", &Y, &Mo, &D) == 3)) {
        /* validate separators strictly enough for fixtures: require YYYY-MM-DD prefix digits */
        if (!(strlen(core) >= 10 && au_is_digit(core[0]) && core[4] == '-' && core[7] == '-'))
            return false;
        Y = atoi(core); Mo = atoi(core + 5); D = atoi(core + 8);
    }
    if (Mo < 1 || Mo > 12 || D < 1 || D > 31) return false;
    tmv.tm_year = Y - 1900; tmv.tm_mon = Mo - 1; tmv.tm_mday = D;
    tmv.tm_hour = h; tmv.tm_min = mi; tmv.tm_sec = (int)sec;
    double base = (double)timegm(&tmv) + (sec - (double)(int)sec);
    *out = base - (double)offset_sec;
    return !(base == 0 && Y != 1970);
}

/* base64url decode → malloc'd bytes (NULL on error) */
static unsigned char *au_b64url_decode(const char *s, size_t *outlen) {
    size_t len = strlen(s);
    while (len > 0 && s[len-1] == '=') len--;
    if (len % 4 == 1) return NULL;
    unsigned char *out = malloc(len * 3 / 4 + 4);
    size_t pos = 0;
    size_t i = 0;
    while (i < len) {
        int vals[4] = {0, 0, 0, 0};
        size_t chunk = len - i < 4 ? len - i : 4;
        for (size_t k = 0; k < chunk; k++) {
            unsigned char c = (unsigned char)s[i + k];
            int v;
            if (c >= 'A' && c <= 'Z') v = c - 'A';
            else if (c >= 'a' && c <= 'z') v = c - 'a' + 26;
            else if (c >= '0' && c <= '9') v = c - '0' + 52;
            else if (c == '-') v = 62;
            else if (c == '_') v = 63;
            else { free(out); return NULL; }
            vals[k] = v;
        }
        out[pos++] = (unsigned char)((vals[0] << 2) | (vals[1] >> 4));
        if (chunk > 2) out[pos++] = (unsigned char)(((vals[1] & 0xF) << 4) | (vals[2] >> 2));
        if (chunk > 3) out[pos++] = (unsigned char)(((vals[2] & 0x3) << 6) | vals[3]);
        i += chunk;
    }
    *outlen = pos;
    return out;
}

/* decode JWT claims → json object (owned) or NULL */
static json_t *au_decode_jwt_claims(const json_t *tokenv) {
    if (!tokenv || tokenv->type != JSON_STRING || !tokenv->str_val) return NULL;
    const char *token = tokenv->str_val;
    size_t dots = 0;
    for (const char *q = token; *q; q++) if (*q == '.') dots++;
    if (dots != 2) return NULL;
    const char *first = strchr(token, '.');
    const char *second = strchr(first + 1, '.');
    size_t plen = (size_t)(second - first - 1);
    char *payload = malloc(plen + 1);
    memcpy(payload, first + 1, plen);
    payload[plen] = '\0';
    size_t rawlen = 0;
    unsigned char *raw = au_b64url_decode(payload, &rawlen);
    free(payload);
    if (!raw) return NULL;
    char *text = malloc(rawlen + 1);
    memcpy(text, raw, rawlen);
    text[rawlen] = '\0';
    free(raw);
    /* strict UTF-8 validity is approximated by json_parse failure handling */
    char *err = NULL;
    json_t *claims = json_parse(text, &err);
    free(err);
    free(text);
    if (!claims || claims->type != JSON_OBJECT) {
        if (claims) json_free(claims);
        return NULL;
    }
    return claims;
}

static double au_now_of(const json_t *fx) {
    const json_t *nv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "now") : NULL;
    return (nv && nv->type == JSON_NUMBER) ? nv->num_val : 0.0;
}
static long long au_skew_of(const json_t *fx, long long dflt) {
    const json_t *v = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "skew_seconds") : NULL;
    return (v && v->type == JSON_NUMBER) ? (long long)v->num_val : dflt;
}

/* PoP: au_codex_expiring_json @ slermes_cli/auth.py:_codex_access_token_is_expiring */
/* fx = {"access_token": any, "skew_seconds": int, "now": float} */
bool au_codex_expiring_json(const json_t *fx) {
    const json_t *tv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "access_token") : NULL;
    json_t *claims = au_decode_jwt_claims(tv);
    bool result = false;
    if (claims) {
        const json_t *exp = json_obj_get(claims, "exp");
        if (exp && exp->type == JSON_NUMBER) {
            long long skew = au_skew_of(fx, 0);
            if (skew < 0) skew = 0;
            result = exp->num_val <= (au_now_of(fx) + (double)skew);
        }
        json_free(claims);
    }
    return result;
}

/* PoP: au_qwen_expiring_json @ slermes_cli/auth.py:_qwen_access_token_is_expiring */
/* fx = {"expiry_date_ms": any, "skew_seconds": int|null, "now": float} */
bool au_qwen_expiring_json(const json_t *fx) {
    const json_t *v = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "expiry_date_ms") : NULL;
    long long expiry_ms = 0;
    bool ok = false;
    if (v && v->type == JSON_NUMBER) { expiry_ms = (long long)v->num_val; ok = true; }
    else if (v && v->type == JSON_BOOL) { expiry_ms = v->bool_val ? 1 : 0; ok = true; }
    else if (v && v->type == JSON_STRING && v->str_val) ok = au_py_int_str(v->str_val, &expiry_ms);
    if (!ok) return true;
    long long skew = au_skew_of(fx, 120);
    if (skew < 0) skew = 0;
    return (au_now_of(fx) + (double)skew) * 1000.0 >= (double)expiry_ms;
}

/* PoP: au_is_expiring_json @ slermes_cli/auth.py:_is_expiring */
/* fx = {"expires_at_iso": any, "skew_seconds": int, "now": float} */
bool au_is_expiring_json(const json_t *fx) {
    const json_t *v = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "expires_at_iso") : NULL;
    double epoch = 0;
    bool has = false;
    if (v && v->type == JSON_STRING && v->str_val)
        has = au_parse_iso_ts(v->str_val, &epoch);
    if (!has) return true;
    long long skew = au_skew_of(fx, 0);
    return epoch <= (au_now_of(fx) + (double)skew);
}

/* scope values collector: add scopes from str (comma→space split) or list of str (recursive) */
static void au_add_scopes(const json_t *v, char scopes[][128], size_t *n, size_t maxn) {
    if (!v) return;
    if (v->type == JSON_STRING && v->str_val) {
        char buf[1200];
        snprintf(buf, sizeof(buf), "%s", v->str_val);
        for (size_t i = 0; buf[i]; i++) if (buf[i] == ',') buf[i] = ' ';
        const char *p = buf;
        while (*p) {
            while (*p == ' ' || *p == '\t' || *p == '\n' || *p == '\r') p++;
            if (!*p) break;
            const char *e = p;
            while (*e && *e != ' ' && *e != '\t' && *e != '\n' && *e != '\r') e++;
            size_t tl = (size_t)(e - p);
            if (tl > 0 && *n < maxn) {
                if (tl >= 128) tl = 127;
                memcpy(scopes[*n], p, tl);
                scopes[*n][tl] = '\0';
                (*n)++;
            }
            p = e;
        }
    } else if (v->type == JSON_ARRAY) {
        for (size_t i = 0; i < v->c.count; i++) {
            const json_t *it = v->c.items[i];
            if (it && it->type == JSON_STRING)
                au_add_scopes(it, scopes, n, maxn);
        }
    }
}

/* PoP: au_nous_invoke_status_json @ slermes_cli/auth.py:_nous_invoke_jwt_status */
/* fx = {"token": any, "scope": any, "expires_at": any, "obtained_at": any, "min_ttl_seconds": int, "now": float}
 * → reason string or "null" */
char *au_nous_invoke_status_json(const json_t *fx) {
    const json_t *tv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "token") : NULL;
    json_t *claims = au_decode_jwt_claims(tv);
    if (!claims) return strdup("access_token_not_jwt");
    char scopes[64][128];
    size_t nscopes = 0;
    au_add_scopes(fx ? json_obj_get(fx, "scope") : NULL, scopes, &nscopes, 64);
    au_add_scopes(json_obj_get(claims, "scope"), scopes, &nscopes, 64);
    au_add_scopes(json_obj_get(claims, "scp"), scopes, &nscopes, 64);
    bool has_invoke = false;
    for (size_t i = 0; i < nscopes; i++)
        if (strcmp(scopes[i], "inference:invoke") == 0) has_invoke = true;
    if (!has_invoke) {
        json_free(claims);
        return strdup("missing_inference_invoke_scope");
    }
    /* deadline */
    const json_t *exp = json_obj_get(claims, "exp");
    const json_t *iat = json_obj_get(claims, "iat");
    bool has_deadline = exp && exp->type == JSON_NUMBER;
    double deadline = 0;
    if (has_deadline) {
        double received = 0;
        bool has_received = false;
        const json_t *ob = fx ? json_obj_get(fx, "obtained_at") : NULL;
        if (ob && ob->type == JSON_STRING && ob->str_val)
            has_received = au_parse_iso_ts(ob->str_val, &received);
        if (iat && iat->type == JSON_NUMBER && has_received && exp->num_val > iat->num_val)
            deadline = received + (exp->num_val - iat->num_val);
        else
            deadline = exp->num_val;
    }
    long long skew = au_skew_of(fx, 120);
    /* fx carries min_ttl_seconds under its own key */
    {
        const json_t *mv = fx ? json_obj_get(fx, "min_ttl_seconds") : NULL;
        if (mv && mv->type == JSON_NUMBER) skew = (long long)mv->num_val;
    }
    if (skew < 0) skew = 0;
    json_free(claims);
    if (has_deadline) {
        return strdup(deadline <= (au_now_of(fx) + (double)skew) ? "invoke_jwt_expiring" : "null");
    }
    /* _is_expiring(expires_at, skew) */
    const json_t *ev = fx ? json_obj_get(fx, "expires_at") : NULL;
    double epoch = 0;
    bool has_exp = ev && ev->type == JSON_STRING && ev->str_val &&
                   au_parse_iso_ts(ev->str_val, &epoch);
    bool expiring = !has_exp || epoch <= (au_now_of(fx) + (double)skew);
    return strdup(expiring ? "invoke_jwt_expiry_unknown_or_expiring" : "null");
}

/* PoP: au_agent_key_usable_json @ slermes_cli/auth.py:_agent_key_is_usable */
/* fx = {"state": {...}, "min_ttl_seconds": int, "now": float} */
bool au_agent_key_usable_json(const json_t *fx) {
    const json_t *state = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "state") : NULL;
    if (!state || state->type != JSON_OBJECT) return false;
    const json_t *key = json_obj_get(state, "agent_key");
    bool nonempty = key && key->type == JSON_STRING && key->str_val &&
                    key->str_val[0] != '\0';
    if (nonempty) {
        const char *q = key->str_val;
        while (*q == ' ' || *q == '\t') q++;
        if (!*q) nonempty = false;
    }
    if (!nonempty) return false;
    /* build sub-fx for status fn */
    json_t *sub = json_object();
    json_object_set(sub, "token", json_copy(key));
    const json_t *sv = json_obj_get(state, "scope");
    if (sv) json_object_set(sub, "scope", json_copy(sv));
    const json_t *ev = json_obj_get(state, "agent_key_expires_at");
    if (ev) json_object_set(sub, "expires_at", json_copy(ev));
    const json_t *ov = json_obj_get(state, "agent_key_obtained_at");
    if (ov) json_object_set(sub, "obtained_at", json_copy(ov));
    long long min_ttl = 0;
    {
        const json_t *mv = fx ? json_obj_get(fx, "min_ttl_seconds") : NULL;
        if (mv && mv->type == JSON_NUMBER) min_ttl = (long long)mv->num_val;
    }
    if (min_ttl < 0) min_ttl = 0;
    json_object_set(sub, "min_ttl_seconds", json_int((int)min_ttl));
    const json_t *nowv = fx ? json_obj_get(fx, "now") : NULL;
    if (nowv) json_object_set(sub, "now", json_copy(nowv));
    char *st = au_nous_invoke_status_json(sub);
    json_free(sub);
    bool usable = st && strcmp(st, "null") == 0;
    free(st);
    return usable;
}

/* PoP: au_token_fingerprint_json @ slermes_cli/auth.py:_token_fingerprint */
/* fx = {"token": any} → 12-hex or "null" */
#include "crypto.h"
char *au_token_fingerprint_json(const json_t *fx) {
    const json_t *tv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "token") : NULL;
    if (!tv || tv->type != JSON_STRING || !tv->str_val) return strdup("null");
    char cleaned[1200];
    au_strip_into(tv->str_val, cleaned, sizeof(cleaned));
    if (!cleaned[0]) return strdup("null");
    unsigned char hash[CRYPTO_SHA256_LEN];
    crypto_sha256((const unsigned char *)cleaned, strlen(cleaned), hash);
    char out[13];
    for (int i = 0; i < 6; i++)
        snprintf(out + i * 2, 3, "%02x", hash[i]);
    out[12] = '\0';
    return strdup(out);
}

/* PoP: au_has_usable_secret_json @ slermes_cli/auth.py:has_usable_secret */
/* fx = {"value": any, "min_length": int} */
bool au_has_usable_secret_json(const json_t *fx) {
    const json_t *v = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "value") : NULL;
    if (!v || v->type != JSON_STRING || !v->str_val) return false;
    const json_t *mv = fx ? json_obj_get(fx, "min_length") : NULL;
    long long min_length = (mv && mv->type == JSON_NUMBER) ? (long long)mv->num_val : 4;
    char cleaned[1200];
    au_strip_into(v->str_val, cleaned, sizeof(cleaned));
    /* len(cleaned) codepoints */
    size_t cps = 0;
    for (size_t i = 0; cleaned[i]; i++)
        if (((unsigned char)cleaned[i] & 0xC0) != 0x80) cps++;
    if ((long)cps < min_length) return false;
    char low[1200];
    size_t pos = 0;
    for (size_t i = 0; cleaned[i] && pos + 1 < sizeof(low); i++) {
        unsigned char c = (unsigned char)cleaned[i];
        low[pos++] = (char)((c >= 'A' && c <= 'Z') ? c + 32 : c);
    }
    low[pos] = '\0';
    static const char *const PLACEHOLDERS[] = {
        "null", "your_api_key", "*", "your_api_key_here", "changeme",
        "dummy", "example", "**", "your-api-key", "none", "***",
        "placeholder", NULL};
    for (int i = 0; PLACEHOLDERS[i]; i++)
        if (strcmp(low, PLACEHOLDERS[i]) == 0) return false;
    /* _is_placeholder_shape */
    size_t ll = strlen(low);
    if (ll >= 6 && strncmp(low, "your_", 5) == 0 && strcmp(low + ll - 5, "_here") == 0)
        return false;
    static const char *const PREFIXES[] = {"sk-", "ghp_", "hf_", NULL};
    for (int i = 0; PREFIXES[i]; i++) {
        size_t pl = strlen(PREFIXES[i]);
        if (strncmp(low, PREFIXES[i], pl) == 0) {
            const char *tail = low + pl;
            if (*tail) {
                bool allx = true;
                for (const char *t = tail; *t; t++)
                    if (*t != 'x') { allx = false; break; }
                if (allx) return false;
            }
        }
    }
    {
        char stripped[1200];
        size_t sp = 0;
        for (size_t i = 0; low[i]; i++) {
            char c = low[i];
            if (c == ' ' || c == '-' || c == '_') continue;
            stripped[sp++] = c;
        }
        stripped[sp] = '\0';
        if (sp > 0) {
            bool allx = true;
            for (size_t i = 0; i < sp; i++)
                if (stripped[i] != 'x') { allx = false; break; }
            if (allx) return false;
        }
    }
    return true;
}

/* PoP: au_get_config_provider_json @ slermes_cli/auth.py:_get_config_provider */
/* fx = {"config": {...}|null, "raises": bool} → provider or "null" */
char *au_get_config_provider_json(const json_t *fx) {
    const json_t *rv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "raises") : NULL;
    if (rv && rv->type == JSON_BOOL && rv->bool_val) return strdup("null");
    const json_t *config = fx ? json_obj_get(fx, "config") : NULL;
    if (!config || config->type != JSON_OBJECT) return strdup("null");
    const json_t *model = json_obj_get(config, "model");
    const json_t *provider = model && model->type == JSON_OBJECT ? json_obj_get(model, "provider") : NULL;
    if (!provider || provider->type != JSON_STRING || !provider->str_val) return strdup("null");
    char low[512];
    size_t pos = 0;
    const char *q = provider->str_val;
    while (*q == ' ' || *q == '\t' || *q == '\n' || *q == '\r') q++;
    size_t len = strlen(q);
    while (len > 0 && (q[len-1] == ' ' || q[len-1] == '\t' ||
                        q[len-1] == '\n' || q[len-1] == '\r')) len--;
    for (size_t i = 0; i < len && pos + 1 < sizeof(low); i++) {
        unsigned char c = (unsigned char)q[i];
        low[pos++] = (char)((c >= 'A' && c <= 'Z') ? c + 32 : c);
    }
    low[pos] = '\0';
    return strdup(low[0] ? low : "null");
}

/* PoP: au_normalize_lmstudio_url_json @ slermes_cli/auth.py:_normalize_lmstudio_runtime_base_url */
/* fx = {"base_url": str|null} */
char *au_normalize_lmstudio_url_json(const json_t *fx) {
    const json_t *bv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "base_url") : NULL;
    const char *base_url = (bv && bv->type == JSON_STRING && bv->str_val) ? bv->str_val : "";
    char root[1200];
    au_strip_into(base_url, root, sizeof(root));
    size_t len = strlen(root);
    while (len > 0 && root[len-1] == '/') root[--len] = '\0';
    static const char *const SUFFIXES[] = {"/api/v1", "/api", "/v1", NULL};
    for (int i = 0; SUFFIXES[i]; i++) {
        size_t sl = strlen(SUFFIXES[i]);
        if (len >= sl && strcmp(root + len - sl, SUFFIXES[i]) == 0) {
            root[len - sl] = '\0';
            len = strlen(root);
            while (len > 0 && root[len-1] == '/') root[--len] = '\0';
            break;
        }
    }
    char *out = NULL;
    asprintf(&out, "%s/v1", root[0] ? root : "http://127.0.0.1:1234");
    return out;
}

/* PoP: au_optional_base_url_json @ slermes_cli/auth.py:_optional_base_url */
/* fx = {"value": any} */
char *au_optional_base_url_json(const json_t *fx) {
    const json_t *v = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "value") : NULL;
    if (!v || v->type != JSON_STRING || !v->str_val) return strdup("null");
    char buf[1200];
    au_strip_into(v->str_val, buf, sizeof(buf));
    size_t len = strlen(buf);
    while (len > 0 && buf[len-1] == '/') buf[--len] = '\0';
    return strdup(buf[0] ? buf : "null");
}

/* PoP: au_display_name_json @ slermes_cli/auth.py:get_auth_provider_display_name */
/* fx = {"provider_id": str, "registry": {id: name}} — missing → original id unchanged */
char *au_display_name_json(const json_t *fx) {
    const json_t *pv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "provider_id") : NULL;
    const char *provider_id = (pv && pv->type == JSON_STRING && pv->str_val) ? pv->str_val : "";
    char norm[512];
    {
        const char *q = provider_id;
        while (*q == ' ' || *q == '\t' || *q == '\n' || *q == '\r') q++;
        size_t len = strlen(q);
        while (len > 0 && (q[len-1] == ' ' || q[len-1] == '\t' ||
                            q[len-1] == '\n' || q[len-1] == '\r')) len--;
        size_t pos = 0;
        for (size_t i = 0; i < len && pos + 1 < sizeof(norm); i++) {
            unsigned char c = (unsigned char)q[i];
            norm[pos++] = (char)((c >= 'A' && c <= 'Z') ? c + 32 : c);
        }
        norm[pos] = '\0';
    }
    const json_t *reg = fx ? json_obj_get(fx, "registry") : NULL;
    if (reg && reg->type == JSON_OBJECT) {
        const json_t *nv = json_obj_get(reg, norm);
        if (nv && nv->type == JSON_STRING && nv->str_val) return strdup(nv->str_val);
    }
    return strdup(provider_id);
}

/* PoP: au_is_terminal_refresh_json @ slermes_cli/auth.py:_is_terminal_refresh_error (partial per provider) */
/* fx = {"is_auth_error": bool, "provider": str, "expected_provider": str, "code": str,
 *       "terminal_codes": [str], "relogin_required": bool} */
bool au_is_terminal_refresh_json(const json_t *fx) {
    bool is_auth = false, relogin = false;
    const char *provider = "", *expected = "", *code = "";
    const json_t *codes = NULL;
    if (fx && fx->type == JSON_OBJECT) {
        const json_t *v;
        v = json_obj_get(fx, "is_auth_error"); if (v && v->type == JSON_BOOL) is_auth = v->bool_val;
        v = json_obj_get(fx, "relogin_required"); if (v && v->type == JSON_BOOL) relogin = v->bool_val;
        v = json_obj_get(fx, "provider"); if (v && v->type == JSON_STRING && v->str_val) provider = v->str_val;
        v = json_obj_get(fx, "expected_provider"); if (v && v->type == JSON_STRING && v->str_val) expected = v->str_val;
        v = json_obj_get(fx, "code"); if (v && v->type == JSON_STRING && v->str_val) code = v->str_val;
        codes = json_obj_get(fx, "terminal_codes");
    }
    if (!is_auth) return false;
    if (strcmp(provider, expected) != 0) return false;
    bool code_ok = false;
    if (codes && codes->type == JSON_ARRAY) {
        for (size_t i = 0; i < codes->c.count; i++) {
            const json_t *it = codes->c.items[i];
            if (it && it->type == JSON_STRING && it->str_val &&
                strcmp(it->str_val, code) == 0) code_ok = true;
        }
    }
    return code_ok && relogin;
}
