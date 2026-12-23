/*
 * change_watcher.c — C port of upstream Slermes tui_gateway/change_watcher.py.
 * Gate: w14_changewatc_e37815
 *
 * PoP: w14_changewatc_e37815_skin_payload @ tui_gateway/change_watcher.py:skin_payload
 * PoP: w14_changewatc_e37815_groups_changed_payload @ tui_gateway/change_watcher.py:_groups_changed_payload
 *
 * slermes_cli.skin_engine (init/get_active_skin) and tui_gateway.event_replay
 * (replay_epoch) are stubbed in the oracle; the skin object and epoch are
 * injected as explicit seams from the fixture. The live process-wide
 * itertools.count(1) is mirrored by a static counter that advances once per
 * call, so both processes stay aligned while consuming the same fixture file.
 */
#include "noc_w14_changewatc_e37815.h"
#include "slermes_py_helpers.h"
#include "slermes_json.h"
#include "noc_canon.h"
#include "slermes_crypto.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static char *dupstr(const char *s) { return slermes_strdup_or_empty(s); }

/* New pure ports (no gate yet): off_stock, skin_payload_for_profile, skin_etag. */
int w14_changewatc_e37815_off_stock(const struct json_t *payload);
json_t *w14_changewatc_e37815_skin_payload_for_profile(const struct json_t *payload,
                                                       const char *profile);
char *w14_changewatc_e37815_skin_etag(const struct json_t *payload);

static const char *jstr(const json_t *v) {
    return (v && v->type == JSON_STRING) ? (v->str_val ? v->str_val : "") : NULL;
}

/* Live: (skin.branding or {}).get("help_header", ""). */
static json_t *help_header(const json_t *skin) {
    json_t *branding = json_obj_get(skin, "branding");
    if (json_is_object(branding)) {
        json_t *v = json_obj_get(branding, "help_header");
        return v ? json_copy(v) : json_string("");
    }
    return json_string("");
}

static json_t *field_copy(const json_t *skin, const char *key) {
    json_t *v = json_obj_get(skin, key);
    return v ? json_copy(v) : json_string("");
}

json_t *w14_changewatc_e37815_skin_payload(const struct json_t *config,
                                          const struct json_t *skin) {
    (void)config;  /* init_skin_from_config is stubbed; config only selects the skin */
    if (!json_is_object(skin)) return json_object();  /* live except -> {} */
    json_t *out = json_object();
    json_set(out, "name", field_copy(skin, "name"));
    json_set(out, "colors", field_copy(skin, "colors"));
    json_set(out, "light_colors", field_copy(skin, "light_colors"));
    json_set(out, "dark_colors", field_copy(skin, "dark_colors"));
    json_set(out, "branding", field_copy(skin, "branding"));
    json_set(out, "banner_logo", field_copy(skin, "banner_logo"));
    json_set(out, "banner_hero", field_copy(skin, "banner_hero"));
    json_set(out, "tool_prefix", field_copy(skin, "tool_prefix"));
    json_set(out, "help_header", help_header(skin));
    json_set(out, "customCSS", field_copy(skin, "custom_css"));
    return out;
}

/* PoP: w14_changewatc_e37815_off_stock @ tui_gateway/change_watcher.py:_off_stock
 * bool(payload) and (payload.get("name", "default") != "default" or customCSS.strip()).
 * A missing name counts as "default"; a present non-string name is never "default".
 * Non-string customCSS follows Python truthiness (0/""/false/empty -> nothing). */
int w14_changewatc_e37815_off_stock(const struct json_t *payload) {
    if (!json_is_object(payload) || json_object_size(payload) == 0) return 0;
    const json_t *name = json_obj_get(payload, "name");
    if (name && (name->type != JSON_STRING || strcmp(jstr(name), "default") != 0)) return 1;
    const json_t *css = json_obj_get(payload, "customCSS");
    if (!css) return 0;
    switch (css->type) {
        case JSON_STRING: {
            for (const char *p = jstr(css); *p; p++) {
                if (!strchr(" \t\n\r\f\v", *p)) return 1;
            }
            return 0;
        }
        case JSON_BOOL:
            return css->bool_val ? 1 : 0;
        case JSON_NUMBER:
            return css->num_val != 0.0 ? 1 : 0;
        case JSON_ARRAY:
            return json_len(css) > 0 ? 1 : 0;
        case JSON_OBJECT:
            return json_object_size(css) > 0 ? 1 : 0;
        default:
            return 0;
    }
}

/* PoP: w14_changewatc_e37815_skin_payload_for_profile @ tui_gateway/change_watcher.py:_skin_payload_for_profile
 * Shallow copy of a non-empty dict tagged with its owning profile; {} otherwise. */
json_t *w14_changewatc_e37815_skin_payload_for_profile(const struct json_t *payload,
                                                      const char *profile) {
    if (!json_is_object(payload) || json_object_size(payload) == 0) return json_object();
    json_t *out = json_copy(payload);
    json_set(out, "profile", json_string(profile ? profile : ""));
    return out;
}

/* PoP: w14_changewatc_e37815_skin_etag @ tui_gateway/change_watcher.py:skin_etag
 * sha256(compact sorted-key JSON)[:16]; "" for an empty/failed resolution.
 * Known gap: canonical.c dumps ensure_ascii=False, so non-ASCII skin strings hash
 * the UTF-8 bytes where CPython would hash \uXXXX escapes. */
char *w14_changewatc_e37815_skin_etag(const struct json_t *payload) {
    if (!json_is_object(payload) || json_object_size(payload) == 0) return dupstr("");
    char *blob = canon_canonical_dumps(payload);
    if (!blob) return dupstr("");
    unsigned char digest[CRYPTO_SHA256_LEN];
    crypto_sha256((const unsigned char *)blob, strlen(blob), digest);
    free(blob);
    char *hex = crypto_hex_encode(digest, sizeof(digest));
    if (!hex) return dupstr("");
    char *out = (char *)malloc(17);
    if (!out) { free(hex); return dupstr(""); }
    memcpy(out, hex, 16);
    out[16] = '\0';
    free(hex);
    return out;
}

static int cmp_str(const void *a, const void *b) {
    return strcmp(*(const char *const *)a, *(const char *const *)b);
}

static int str_in(const char *const *list, size_t n, const char *s) {
    for (size_t i = 0; i < n; i++) if (list[i] && !strcmp(list[i], s)) return 1;
    return 0;
}

static int json_equal(const json_t *a, const json_t *b) {
    if (!a && !b) return 1;
    if (!a || !b) return 0;
    char *sa = json_dumps(a, 0), *sb = json_dumps(b, 0);
    int eq = sa && sb && !strcmp(sa, sb);
    free(sa); free(sb);
    return eq;
}

json_t *w14_changewatc_e37815_groups_changed_payload(const struct json_t *before,
                                                     const struct json_t *after,
                                                     const char *epoch) {
    static long long counter = 1;
    long long n = counter++;
    char *moved[128];
    size_t nm = 0;
    if (json_is_object(before)) {
        for (size_t i = 0; i < json_object_size(before) && nm < 128; i++) {
            const char *k = json_object_get_key_at(before, i);
            if (!k || str_in((const char *const *)moved, nm, k)) continue;
            json_t *bv = json_object_get_at(before, i);
            json_t *av = json_obj_get(after, k);
            if (!json_equal(bv, av)) moved[nm++] = dupstr(k);
        }
    }
    if (json_is_object(after)) {
        for (size_t i = 0; i < json_object_size(after) && nm < 128; i++) {
            const char *k = json_object_get_key_at(after, i);
            if (!k || str_in((const char *const *)moved, nm, k)) continue;
            json_t *av = json_object_get_at(after, i);
            json_t *bv = json_obj_get(before, k);
            if (!json_equal(bv, av)) moved[nm++] = dupstr(k);
        }
    }
    json_t *out = json_object();
    int process_wide = str_in((const char *const *)moved, nm, "");
    if (!process_wide) {
        qsort(moved, nm, sizeof(char *), cmp_str);
        json_t *ids = json_array();
        for (size_t i = 0; i < nm; i++) json_append(ids, json_string(moved[i]));
        json_set(out, "room_ids", ids);
    }
    char bid[160];
    snprintf(bid, sizeof(bid), "%s:%lld", epoch ? epoch : "", n);
    json_set(out, "broadcast_id", json_string(bid));
    for (size_t i = 0; i < nm; i++) free(moved[i]);
    return out;
}
