#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "slermes_json.h"

/* PoP: gateway_hosted_room_peer_u_b64encode @ gateway/hosted_room_peer.py:_b64encode */
/* base64.urlsafe_b64encode(value).rstrip(b"=").decode("ascii") over the input's
 * UTF-8 bytes. */
char *gateway_hosted_room_peer_u_b64encode(const char *arg) {
    static const char *T = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_";
    const unsigned char *p = (const unsigned char *)(arg ? arg : "");
    size_t n = strlen((const char *)p);
    size_t cap = ((n + 2) / 3) * 4 + 8, w = 0;
    char *out = malloc(cap);
    for (size_t i = 0; i < n; i += 3) {
        unsigned v = (unsigned)p[i] << 16;
        int have = 1;
        if (i + 1 < n) { v |= (unsigned)p[i+1] << 8; have = 2; }
        if (i + 2 < n) { v |= (unsigned)p[i+2]; have = 3; }
        out[w++] = T[(v >> 18) & 63];
        out[w++] = T[(v >> 12) & 63];
        if (have > 1) out[w++] = T[(v >> 6) & 63];
        if (have > 2) out[w++] = T[v & 63];
    }
    out[w] = 0;
    return out;
}

static bool fx_is_ident_charset(const char *s, size_t len, bool peer_pattern) {
    unsigned char c0 = (unsigned char)s[0];
    if (!((c0 >= 'A' && c0 <= 'Z') || (c0 >= 'a' && c0 <= 'z') || (c0 >= '0' && c0 <= '9')))
        return false;
    (void)peer_pattern;
    for (size_t i = 1; i < len; i++) {
        unsigned char c = (unsigned char)s[i];
        if (!((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') ||
              (c >= '0' && c <= '9') || c == '.' || c == '_' || c == ':' || c == '-'))
            return false;
    }
    return true;
}
static size_t fx_cp_len_range(const char *s, size_t len) {
    size_t n = 0;
    for (size_t i = 0; i < len; i++)
        if (((unsigned char)s[i] & 0xC0) != 0x80) n++;
    return n;
}

/* PoP: hpeer_exact_fields_json @ gateway/hosted_room_peer.py:_exact_fields (partial) */
/* fx like discussion but formats "{label} missing fields:" / "{label} unknown fields:" */
char *hpeer_exact_fields_json(const json_t *fx, char *errbuf, size_t errsz) {
    const json_t *value = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "value") : NULL;
    const json_t *lv = fx ? json_obj_get(fx, "label") : NULL;
    const char *label = (lv && lv->type == JSON_STRING && lv->str_val) ? lv->str_val : "";
    if (!value || value->type != JSON_OBJECT) {
        if (errbuf) snprintf(errbuf, errsz, "HostedRoomPeerError:%s must be an object", label);
        return NULL;
    }
    const json_t *req = fx ? json_obj_get(fx, "required") : NULL;
    const json_t *opt = fx ? json_obj_get(fx, "optional") : NULL;
    char missing[32][300];
    size_t nmis = 0;
    if (req && req->type == JSON_ARRAY) {
        for (size_t i = 0; i < req->c.count; i++) {
            const json_t *it = req->c.items[i];
            const char *k = (it && it->type == JSON_STRING && it->str_val) ? it->str_val : NULL;
            if (!k) continue;
            if (!json_obj_get(value, k) && nmis < 32) snprintf(missing[nmis++], 300, "%s", k);
        }
    }
    for (size_t i = 0; i < nmis; i++)
        for (size_t j = i + 1; j < nmis; j++)
            if (strcmp(missing[j], missing[i]) < 0) {
                char t[300];
                snprintf(t, sizeof(t), "%s", missing[i]);
                snprintf(missing[i], 300, "%s", missing[j]);
                snprintf(missing[j], 300, "%s", t);
            }
    if (nmis) {
        char joined[2000];
        joined[0] = '\0';
        for (size_t i = 0; i < nmis; i++) {
            if (i) strncat(joined, ", ", sizeof(joined) - strlen(joined) - 1);
            strncat(joined, missing[i], sizeof(joined) - strlen(joined) - 1);
        }
        if (errbuf) snprintf(errbuf, errsz, "HostedRoomPeerError:%s missing fields: %s", label, joined);
        return NULL;
    }
    char unknown[64][300];
    size_t nunk = 0;
    for (size_t i = 0; i < value->c.count; i++) {
        const char *k = value->c.keys ? value->c.keys[i] : "";
        bool known = false;
        if (req && req->type == JSON_ARRAY)
            for (size_t j = 0; j < req->c.count; j++) {
                const json_t *it = req->c.items[j];
                if (it && it->type == JSON_STRING && it->str_val && strcmp(it->str_val, k) == 0) known = true;
            }
        if (opt && opt->type == JSON_ARRAY)
            for (size_t j = 0; j < opt->c.count; j++) {
                const json_t *it = opt->c.items[j];
                if (it && it->type == JSON_STRING && it->str_val && strcmp(it->str_val, k) == 0) known = true;
            }
        if (!known && nunk < 64) snprintf(unknown[nunk++], 300, "%s", k);
    }
    for (size_t i = 0; i < nunk; i++)
        for (size_t j = i + 1; j < nunk; j++)
            if (strcmp(unknown[j], unknown[i]) < 0) {
                char t[300];
                snprintf(t, sizeof(t), "%s", unknown[i]);
                snprintf(unknown[i], 300, "%s", unknown[j]);
                snprintf(unknown[j], 300, "%s", t);
            }
    if (nunk) {
        char joined[2000];
        joined[0] = '\0';
        for (size_t i = 0; i < nunk; i++) {
            if (i) strncat(joined, ", ", sizeof(joined) - strlen(joined) - 1);
            strncat(joined, unknown[i], sizeof(joined) - strlen(joined) - 1);
        }
        if (errbuf) snprintf(errbuf, errsz, "HostedRoomPeerError:%s unknown fields: %s", label, joined);
        return NULL;
    }
    return json_dumps_default(value);
}

/* PoP: hpeer_identifier_json @ gateway/hosted_room_peer.py:_identifier */
/* fx = {"value": any, "field": str} — max 256, peer pattern ^[A-Za-z0-9][A-Za-z0-9._:@/-]{0,255}$ */
char *hpeer_identifier_json(const json_t *fx, char *errbuf, size_t errsz) {
    const json_t *v = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "value") : NULL;
    const json_t *fv = fx ? json_obj_get(fx, "field") : NULL;
    const char *field = (fv && fv->type == JSON_STRING && fv->str_val) ? fv->str_val : "";
    if (!v || v->type != JSON_STRING) {
        if (errbuf) snprintf(errbuf, errsz, "HostedRoomPeerError:%s must be a string", field);
        return NULL;
    }
    const char *q = v->str_val ? v->str_val : "";
    while (*q == ' ' || *q == '\t' || *q == '\n' || *q == '\r') q++;
    size_t len = strlen(q);
    while (len > 0 && (q[len-1] == ' ' || q[len-1] == '\t' ||
                        q[len-1] == '\n' || q[len-1] == '\r')) len--;
    bool ok = len > 0 && fx_cp_len_range(q, len) <= 256;
    if (ok) {
        unsigned char c0 = (unsigned char)q[0];
        if (!((c0 >= 'A' && c0 <= 'Z') || (c0 >= 'a' && c0 <= 'z') || (c0 >= '0' && c0 <= '9')))
            ok = false;
        for (size_t i = 1; i < len && ok; i++) {
            unsigned char c = (unsigned char)q[i];
            if (!((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') ||
                  (c >= '0' && c <= '9') || c == '.' || c == '_' || c == ':' ||
                  c == '@' || c == '/' || c == '-'))
                ok = false;
        }
    }
    if (!ok) {
        if (errbuf) snprintf(errbuf, errsz, "HostedRoomPeerError:%s is invalid", field);
        return NULL;
    }
    char *out = malloc(len + 1);
    memcpy(out, q, len);
    out[len] = '\0';
    return out;
}
