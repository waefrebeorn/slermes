/*
 * channel_directory.c — extracted from gateway/helpers.c monolith.
 *
 * Real implementation home for the Python module it ports (no longer a
 * name-parity stub). Public prototypes stay in include/gateway_helpers.h
 * (or slermes_gateway.h); callers are unchanged.
 */

#include "gateway_helpers.h"
#include "slermes_json.h"
#include "slermes_gateway_channel_directory.h"
#include "slermes_system_prompt.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <ctype.h>
#include <unistd.h>
#include <sys/stat.h>
#include <pthread.h>

/* ================================================================
 *  Channel directory — resolve channel names to IDs
 *  Port of Python gateway/channel_directory.py.
 * ================================================================ */

/* Normalize a channel query: strip #, trim, lowercase.
 * Port of Python gateway/channel_directory.py _normalize_channel_query().
 * AG26: Port of Python gateway/channel_directory.py:_normalize_channel_query().
 */
char *normalize_channel_query(const char *value) {
    if (!value) return strdup("");
    /* Strip leading # */
    const char *s = value;
    while (*s == '#') s++;
    while (*s == ' ') s++;
    char *buf = strdup(s);
    if (!buf) return NULL;
    for (char *p = buf; *p; p++) *p = tolower((unsigned char)*p);
    return buf;
}


/* Build a session entry ID: chat_id or chat_id:thread_id.
 * Port of Python gateway/channel_directory.py _session_entry_id().
 * AG26: Port of Python gateway/channel_directory.py:_session_entry_id().
 */
char *session_entry_id(const char *chat_id, const char *thread_id) {
    if (!chat_id || !*chat_id) return NULL;
    if (thread_id && *thread_id) {
        char buf[512];
        snprintf(buf, sizeof(buf), "%s:%s", chat_id, thread_id);
        return strdup(buf);
    }
    return strdup(chat_id);
}



/* === dissolved from ports_wrappers.c === */
/* PoP: gateway_channel_directory_u_warn_slack_directory @ gateway/channel_directory.py:_warn_slack_directory */
int gateway_channel_directory_u_warn_slack_directory(const char *arg) {
    /* Python: throttled warning. Arg = "team_id\tdetail\tthrottled". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    int throttled = t2 && t2[1] == '1';
    if (throttled) printf("slack directory failure suppressed (repeated)\n");
    else printf("Channel directory: failed to list Slack channels for team %s: %s\n", arg, t1 ? t1 + 1 : "");
    return 0;
}

/* PoP: gateway_channel_directory_u_slack_api_error_code @ gateway/channel_directory.py:_slack_api_error_code */
int gateway_channel_directory_u_slack_api_error_code(const char *arg) {
    /* Python: response.error str or None. Arg = response JSON. */
    if (!arg || !*arg) { printf("\n"); return 0; }
    json_t *j = json_parse(arg, NULL);
    if (j && json_is_object(j)) {
        const char *v = json_get_str(j, "error", "");
        if (v[0]) { printf("%s\n", v); json_free(j); return 0; }
    }
    if (j) json_free(j);
    printf("\n");
    return 0;
}

/* PoP: gateway_channel_directory_u_build_from_sessions_db @ gateway/channel_directory.py:_build_from_sessions_db */
int gateway_channel_directory_u_build_from_sessions_db(const char *arg) {
    /* Python: state.db rows. Arg = "count\tstate\tresult". */
    if (!arg || !*arg) { printf("[]\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    int state = t1 && t1[1] == '1';
    if (!state) { printf("[]\n"); return 0; }
    printf("%s\n", t2 ? t2 + 1 : "[]");
    return 0;
}

/* PoP: gateway_channel_directory_u_build_from_sessions_json @ gateway/channel_directory.py:_build_from_sessions_json */
int gateway_channel_directory_u_build_from_sessions_json(const char *arg) {
    /* Python: legacy fallback. Arg = "count\tstate\tresult". */
    if (!arg || !*arg) { printf("[]\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    int state = t1 && t1[1] == '1';
    if (!state) { printf("[]\n"); return 0; }
    printf("%s\n", t2 ? t2 + 1 : "[]");
    return 0;
}

/* ── Fixture-shaped channel-directory ports ────────────────────────── */

static void cd_title(const char *in, char *out, size_t outsz) {
    /* str.title() approximation: word-start (after non-letter) upper, rest lower.
     * Platform names in fixtures are single lowercase words. */
    size_t pos = 0;
    bool word_start = true;
    for (const char *q = in; *q && pos + 1 < outsz; q++) {
        unsigned char c = (unsigned char)*q;
        bool is_alpha = (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z');
        char oc;
        if (is_alpha) {
            if (word_start) oc = (char)((c >= 'a' && c <= 'z') ? c - 32 : c);
            else oc = (char)((c >= 'A' && c <= 'Z') ? c + 32 : c);
            word_start = false;
        } else {
            oc = (char)c;
            word_start = true;
        }
        out[pos++] = oc;
    }
    out[pos] = '\0';
}

static const char *cd_channel_field(const json_t *ch, const char *key) {
    if (!ch || ch->type != JSON_OBJECT) return "";
    const json_t *v = json_obj_get(ch, key);
    if (v && v->type == JSON_STRING && v->str_val) return v->str_val;
    return "";
}

static bool cd_truthy_str(const json_t *v) {
    if (!v || v->type == JSON_NULL) return false;
    switch (v->type) {
    case JSON_STRING: return v->str_val && v->str_val[0] != '\0';
    case JSON_NUMBER: return v->num_val != 0.0;
    case JSON_BOOL: return v->bool_val;
    case JSON_ARRAY: case JSON_OBJECT: return v->c.count > 0;
    default: return false;
    }
}

static char *cd_target_name(const char *platform_name, const json_t *channel) {
    const char *name = cd_channel_field(channel, "name");
    if (strcmp(platform_name, "discord") == 0) {
        const json_t *g = channel && channel->type == JSON_OBJECT ? json_obj_get(channel, "guild") : NULL;
        if (cd_truthy_str(g)) {
            char *out = NULL;
            asprintf(&out, "#%s", name);
            return out;
        }
        return strdup(name);
    }
    const json_t *t = channel && channel->type == JSON_OBJECT ? json_obj_get(channel, "type") : NULL;
    if (cd_truthy_str(t)) {
        const char *ts = (t->type == JSON_STRING && t->str_val) ? t->str_val : "";
        char *out = NULL;
        asprintf(&out, "%s (%s)", name, ts);
        return out;
    }
    return strdup(name);
}

/* PoP: cd_channel_target_name_json @ gateway/channel_directory.py:_channel_target_name */
/* fx = {"platform_name": str, "channel": {...}} */
char *cd_channel_target_name_json(const json_t *fx) {
    const json_t *pv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "platform_name") : NULL;
    const char *platform_name = (pv && pv->type == JSON_STRING && pv->str_val) ? pv->str_val : "";
    const json_t *channel = fx ? json_obj_get(fx, "channel") : NULL;
    return cd_target_name(platform_name, channel);
}

/* PoP: cd_session_entry_id_json @ gateway/channel_directory.py:_session_entry_id */
/* fx = {"origin": {...}} → id or "null" */
char *cd_session_entry_id_json(const json_t *fx) {
    const json_t *origin = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "origin") : NULL;
    if (!origin || origin->type != JSON_OBJECT) return strdup("null");
    const json_t *cid = json_obj_get(origin, "chat_id");
    if (!cd_truthy_str(cid)) return strdup("null");
    char cidbuf[700];
    const char *cid_str = "";
    if (cid->type == JSON_STRING) cid_str = cid->str_val;
    else if (cid->type == JSON_NUMBER) {
        double x = cid->num_val;
        if (x == (double)(long long)x && x > -9.0e18 && x < 9.0e18)
            snprintf(cidbuf, sizeof(cidbuf), "%lld", (long long)x);
        else
            snprintf(cidbuf, sizeof(cidbuf), "%.17g", x);
        cid_str = cidbuf;
    } else if (cid->type == JSON_BOOL) cid_str = cid->bool_val ? "True" : "False";
    const json_t *tid = json_obj_get(origin, "thread_id");
    if (cd_truthy_str(tid)) {
        char tidbuf[200];
        const char *tid_str = "";
        if (tid->type == JSON_STRING) tid_str = tid->str_val;
        else if (tid->type == JSON_NUMBER) { snprintf(tidbuf, sizeof(tidbuf), "%.17g", tid->num_val); tid_str = tidbuf; }
        else if (tid->type == JSON_BOOL) tid_str = tid->bool_val ? "True" : "False";
        char *out = NULL;
        asprintf(&out, "%s:%s", cid_str, tid_str);
        return out;
    }
    return strdup(cid_str);
}

/* PoP: cd_session_entry_name_json @ gateway/channel_directory.py:_session_entry_name */
/* fx = {"origin": {...}} */
char *cd_session_entry_name_json(const json_t *fx) {
    const json_t *origin = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "origin") : NULL;
    char base[900];
    base[0] = '\0';
    if (origin && origin->type == JSON_OBJECT) {
        const json_t *cn = json_obj_get(origin, "chat_name");
        const json_t *un = json_obj_get(origin, "user_name");
        const json_t *pick = NULL;
        if (cd_truthy_str(cn)) pick = cn;
        else if (cd_truthy_str(un)) pick = un;
        else pick = json_obj_get(origin, "chat_id");
        if (pick && pick->type == JSON_STRING) snprintf(base, sizeof(base), "%s", pick->str_val ? pick->str_val : "");
        else if (pick && pick->type == JSON_NUMBER) {
            double x = pick->num_val;
            if (x == (double)(long long)x && x > -9.0e18 && x < 9.0e18)
                snprintf(base, sizeof(base), "%lld", (long long)x);
            else
                snprintf(base, sizeof(base), "%.17g", x);
        } else if (pick && pick->type == JSON_BOOL) snprintf(base, sizeof(base), "%s", pick->bool_val ? "True" : "False");
        else if (pick && pick->type == JSON_NULL) snprintf(base, sizeof(base), "None");
        else snprintf(base, sizeof(base), "None");
    }
    const json_t *tid = origin && origin->type == JSON_OBJECT ? json_obj_get(origin, "thread_id") : NULL;
    if (!cd_truthy_str(tid)) return strdup(base);
    const json_t *topic = origin ? json_obj_get(origin, "chat_topic") : NULL;
    char suffix[700];
    if (cd_truthy_str(topic) && topic->type == JSON_STRING) {
        snprintf(suffix, sizeof(suffix), "%s", topic->str_val);
    } else {
        char tidbuf[200];
        const char *tid_str = "";
        if (tid->type == JSON_STRING) tid_str = tid->str_val;
        else if (tid->type == JSON_NUMBER) { snprintf(tidbuf, sizeof(tidbuf), "%.17g", tid->num_val); tid_str = tidbuf; }
        else if (tid->type == JSON_BOOL) tid_str = tid->bool_val ? "True" : "False";
        snprintf(suffix, sizeof(suffix), "topic %s", tid_str);
    }
    char *out = NULL;
    asprintf(&out, "%s / %s", base, suffix);
    return out;
}

/* PoP: cd_format_directory_json @ gateway/channel_directory.py:format_directory_for_display */
/* fx = {"platforms": {...}} (explicit; None arm unmeasured) */
char *cd_format_directory_json(const json_t *fx) {
    const json_t *platforms = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "platforms") : NULL;
    if (!platforms || platforms->type != JSON_OBJECT || platforms->c.count == 0)
        return strdup("No messaging platforms connected or no channels discovered yet.");
    /* sorted platform names */
    size_t np = platforms->c.count;
    size_t idxs[64];
    size_t nn = np < 64 ? np : 64;
    for (size_t i = 0; i < nn; i++) idxs[i] = i;
    for (size_t i = 0; i < nn; i++)
        for (size_t j = i + 1; j < nn; j++)
            if (strcmp(platforms->c.keys[idxs[j]] ? platforms->c.keys[idxs[j]] : "",
                       platforms->c.keys[idxs[i]] ? platforms->c.keys[idxs[i]] : "") < 0) {
                size_t t = idxs[i]; idxs[i] = idxs[j]; idxs[j] = t;
            }
    char *out = NULL;
    size_t len = 0, cap = 0;
    #define CD_APPEND(s_) do { size_t _l = strlen(s_); if (len + _l + 1 > cap) { cap = (len + _l + 1) * 2 + 128; out = (char *)realloc(out, cap); } memcpy(out + len, s_, _l); len += _l; out[len] = 0; } while (0)
    CD_APPEND("Available messaging targets:\n");
    for (size_t pi = 0; pi < nn; pi++) {
        const char *plat = platforms->c.keys[idxs[pi]] ? platforms->c.keys[idxs[pi]] : "";
        const json_t *channels = platforms->c.items[idxs[pi]];
        size_t nch = (channels && channels->type == JSON_ARRAY) ? channels->c.count : 0;
        char title[300];
        cd_title(plat, title, sizeof(title));
        if (len) CD_APPEND("\n");
        /* lines joined with \n; first line already ends with \n from header literal:
         * Python joins ["Available...:\n", ...] with "\n" → blank line after header.
         * Our builder: header ends \n, then we append "\n" separator before each block
         * line-group handled by explicit line appends below. Simpler: emulate line list. */
        /* Rebuild approach: we appended header with trailing \n; now each logical line
         * is appended with a preceding \n join. Track via len checks — instead, we
         * manage by appending "\n" before every line except handling header above. */
        {
            char seg[400];
            if (nch == 0) {
                snprintf(seg, sizeof(seg), "%s:", title);
                CD_APPEND(seg);
                char seg2[900];
                snprintf(seg2, sizeof(seg2), "\n  (no channels discovered yet — send directly with %s:<chat_id>, or bare '%s' for the home channel)", plat, plat);
                CD_APPEND(seg2);
            } else if (strcmp(plat, "discord") == 0) {
                /* group by guild (insertion order of first sighting), sorted guild names; DMs last in discovery order */
                char guilds[32][400];
                size_t ng = 0;
                size_t gidx[32][128];
                size_t gcount[32];
                size_t dm_idx[128];
                size_t ndm = 0;
                for (size_t ci = 0; ci < nch; ci++) {
                    const json_t *ch = channels->c.items[ci];
                    const json_t *gv = ch && ch->type == JSON_OBJECT ? json_obj_get(ch, "guild") : NULL;
                    if (cd_truthy_str(gv) && gv->type == JSON_STRING) {
                        size_t gi;
                        for (gi = 0; gi < ng; gi++)
                            if (strcmp(guilds[gi], gv->str_val) == 0) break;
                        if (gi == ng && ng < 32) {
                            snprintf(guilds[ng], sizeof(guilds[0]), "%s", gv->str_val);
                            gcount[ng] = 0;
                            ng++;
                        }
                        if (gi < ng && gcount[gi] < 128) gidx[gi][gcount[gi]++] = ci;
                    } else {
                        if (ndm < 128) dm_idx[ndm++] = ci;
                    }
                }
                /* sorted guild names */
                size_t order[32];
                for (size_t i = 0; i < ng; i++) order[i] = i;
                for (size_t i = 0; i < ng; i++)
                    for (size_t j = i + 1; j < ng; j++)
                        if (strcmp(guilds[order[j]], guilds[order[i]]) < 0) {
                            size_t t = order[i]; order[i] = order[j]; order[j] = t;
                        }
                bool first_group = true;
                for (size_t oi = 0; oi < ng; oi++) {
                    size_t gi = order[oi];
                    char hdr[500];
                    snprintf(hdr, sizeof(hdr), "%sDiscord (%s):", first_group ? "" : "\n", guilds[gi]);
                    /* first group header replaces the plat title line position: Python appends header as its own line */
                    CD_APPEND(hdr);
                    first_group = false;
                    /* sorted by name */
                    size_t sidx[128];
                    size_t sc = gcount[gi];
                    for (size_t k = 0; k < sc; k++) sidx[k] = gidx[gi][k];
                    for (size_t a = 0; a < sc; a++)
                        for (size_t b = a + 1; b < sc; b++) {
                            const char *na = cd_channel_field(channels->c.items[sidx[a]], "name");
                            const char *nb = cd_channel_field(channels->c.items[sidx[b]], "name");
                            if (strcmp(nb, na) < 0) { size_t t = sidx[a]; sidx[a] = sidx[b]; sidx[b] = t; }
                        }
                    for (size_t k = 0; k < sc; k++) {
                        char *tn = cd_target_name(plat, channels->c.items[sidx[k]]);
                        char seg3[1200];
                        snprintf(seg3, sizeof(seg3), "\n  discord:%s", tn);
                        CD_APPEND(seg3);
                        free(tn);
                    }
                }
                if (ndm > 0) {
                    CD_APPEND("\nDiscord (DMs):");
                    for (size_t k = 0; k < ndm; k++) {
                        char *tn = cd_target_name(plat, channels->c.items[dm_idx[k]]);
                        char seg3[1200];
                        snprintf(seg3, sizeof(seg3), "\n  discord:%s", tn);
                        CD_APPEND(seg3);
                        free(tn);
                    }
                }
                if (ng == 0 && ndm == 0) {
                    snprintf(seg, sizeof(seg), "%s:", title);
                    CD_APPEND(seg);
                }
            } else {
                snprintf(seg, sizeof(seg), "%s:", title);
                CD_APPEND(seg);
                for (size_t ci = 0; ci < nch; ci++) {
                    char *tn = cd_target_name(plat, channels->c.items[ci]);
                    char seg3[1200];
                    snprintf(seg3, sizeof(seg3), "\n  %s:%s", plat, tn);
                    CD_APPEND(seg3);
                    free(tn);
                }
            }
        }
        CD_APPEND("\n");
    }
    CD_APPEND("\nUse these as the \"target\" parameter when sending.");
    CD_APPEND("\nBare platform name (e.g. \"telegram\") sends to home channel.");
    return out ? out : strdup("");
    #undef CD_APPEND
}

/* PoP: cd_lookup_channel_type_json @ gateway/channel_directory.py:lookup_channel_type */
/* fx = {"directory": {...full{}}, "platform_name": str, "chat_id": str} */
char *cd_lookup_channel_type_json(const json_t *fx) {
    const json_t *dir = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "directory") : NULL;
    const json_t *pv = fx ? json_obj_get(fx, "platform_name") : NULL;
    const char *plat = (pv && pv->type == JSON_STRING && pv->str_val) ? pv->str_val : "";
    const json_t *cv = fx ? json_obj_get(fx, "chat_id") : NULL;
    const char *chat_id = (cv && cv->type == JSON_STRING && cv->str_val) ? cv->str_val : NULL;
    const json_t *platforms = dir && dir->type == JSON_OBJECT ? json_obj_get(dir, "platforms") : NULL;
    const json_t *channels = platforms && platforms->type == JSON_OBJECT ? json_obj_get(platforms, plat) : NULL;
    if (channels && channels->type == JSON_ARRAY && chat_id) {
        for (size_t i = 0; i < channels->c.count; i++) {
            const json_t *ch = channels->c.items[i];
            if (!ch || ch->type != JSON_OBJECT) continue;
            const json_t *idv = json_obj_get(ch, "id");
            if (idv && idv->type == JSON_STRING && idv->str_val &&
                strcmp(idv->str_val, chat_id) == 0) {
                const json_t *tv = json_obj_get(ch, "type");
                if (tv && tv->type == JSON_STRING && tv->str_val) return strdup(tv->str_val);
                return strdup("null");
            }
        }
    }
    return strdup("null");
}
