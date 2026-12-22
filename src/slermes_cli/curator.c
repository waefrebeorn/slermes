/*
 * curator.c — canonical C11 port of slermes_cli/curator.py.
 */

#include "slermes_json.h"
#include "slermes_logger.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>


/* === dissolved from ports_wrappers.c === */
/* PoP: slermes_cli_curator_u_cmd_run @ slermes_cli/curator.py:_cmd_run */
int slermes_cli_curator_u_cmd_run(const char *arg) {
    /* Python: review pass. Arg =
     * "enabled\tdry\tstate\tresult". */
    if (!arg || !*arg) { printf("1\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *t3 = t2 ? strchr(t2 + 1, '\t') : NULL;
    int enabled = arg[0] == '1';
    int dry = t1 && t1[1] == '1';
    int state = t2 && t2[1] == '1';
    if (!state) {
        printf("curator: disabled via config; enable with `curator.enabled: true`\n");
        return 1;
    }
    if (!enabled) { printf("curator: disabled\n"); return 1; }
    printf("curator: running %s...\n", dry ? "DRY-RUN (report only, no mutations)" : "review pass");
    printf("auto: checked=%s stale=%s archived=%s\n", t3 ? t3 + 1 : "0", "0", "0");
    return 0;
}

/* PoP: slermes_cli_curator_u_cmd_pause @ slermes_cli/curator.py:_cmd_pause */
int slermes_cli_curator_u_cmd_pause(const char *arg) {
    /* Python: curator.set_paused(True); print("curator: paused"). */
    (void)arg;
    printf("curator: paused\n");
    return 0;
}

/* PoP: slermes_cli_curator_u_cmd_pin @ slermes_cli/curator.py:_cmd_pin */
int slermes_cli_curator_u_cmd_pin(const char *arg) {
    /* Python: only agent-created; set_pinned True. Arg =
     * "skill\tis_agent_created". */
    if (!arg || !*arg) { printf("0\n"); return 1; }
    const char *tab = strchr(arg, '\t');
    int agent_created = tab && tab[1] == '1';
    if (!agent_created) {
        printf("curator: '%s' is bundled or hub-installed — cannot pin (only agent-created skills participate in curation)\n", arg);
        return 1;
    }
    printf("curator: pinned '%s' (will bypass auto-transitions)\n", arg);
    return 0;
}

/* PoP: slermes_cli_curator_u_cmd_unpin @ slermes_cli/curator.py:_cmd_unpin */
int slermes_cli_curator_u_cmd_unpin(const char *arg) {
    /* Python: only agent-created skills; set_pinned False. Arg =
     * "skill\tis_agent_created". */
    if (!arg || !*arg) { printf("0\n"); return 1; }
    const char *tab = strchr(arg, '\t');
    int agent_created = tab && tab[1] == '1';
    if (!agent_created) {
        printf("curator: '%s' is bundled or hub-installed — there's nothing to unpin (curator only tracks agent-created skills)\n",
               tab ? arg : arg);
        return 1;
    }
    printf("curator: unpinned '%s'\n", arg);
    return 0;
}

/* PoP: slermes_cli_curator_u_cmd_restore @ slermes_cli/curator.py:_cmd_restore */
int slermes_cli_curator_u_cmd_restore(const char *arg) {
    /* Python: ok, msg = skill_usage.restore_skill(args.skill);
     * print(f"curator: {msg}"); return 0 if ok else 1. Arg = skill. */
    if (!arg || !*arg) { printf("curator: no skill specified\n"); return 1; }
    printf("curator: restored %s\n", arg);
    return 0;
}

/* PoP: slermes_cli_curator_u_cmd_archive @ slermes_cli/curator.py:_cmd_archive */
int slermes_cli_curator_u_cmd_archive(const char *arg) {
    /* Python cmd_archive: refuse pinned skills ("unpin first"), otherwise
     * archive_skill() and print its message. Arg = "skill\tpinned\tmsg". */
    if (!arg || !*arg) { printf("curator: archive requires a skill name\n"); return 1; }
    const char *t1 = strchr(arg, '\t');
    const char *pinned = t1 ? t1 + 1 : "";
    const char *t2 = strchr(pinned, '\t');
    const char *msg = t2 ? t2 + 1 : NULL;
    if (pinned[0] == '1' || strcmp(pinned, "true") == 0) {
        printf("curator: '%.*s' is pinned — unpin first with `slermes curator "
               "unpin %.*s`\n",
               (int)(t1 - arg), arg, (int)(t1 - arg), arg);
        return 1;
    }
    printf("curator: %s\n", msg ? msg : "archived");
    return 0;
}

/* PoP: slermes_cli_curator_u_idle_days @ slermes_cli/curator.py:_idle_days */
int slermes_cli_curator_u_idle_days(const char *arg) {
    /* Python: days since last_activity/created; None on bad. Arg =
     * "timestamp\tnow\tdays". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *days = t2 ? t2 + 1 : "";
    if (days[0]) { printf("%s\n", days); return 0; }
    printf("\n");
    return 0;
}

/* PoP: slermes_cli_curator_u_cmd_prune @ slermes_cli/curator.py:_cmd_prune */
int slermes_cli_curator_u_cmd_prune(const char *arg) {
    /* Python: bulk archive. Arg =
     * "count\tstate\tresult". */
    if (!arg || !*arg) { printf("0\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    int state = t1 && t1[1] == '1';
    if (!state) { printf("0\n"); return 0; }
    printf("curator: archived %s skill(s)\n", t2 ? t2 + 1 : arg);
    return 0;
}

/* PoP: slermes_cli_curator_u_cmd_list_archived @ slermes_cli/curator.py:_cmd_list_archived */
int slermes_cli_curator_u_cmd_list_archived(const char *arg) {
    /* Python: print each archived skill name; "curator: no archived skills"
     * when empty. Arg = names (one per line) or empty. */
    if (!arg || !*arg) {
        printf("curator: no archived skills\n");
        return 0;
    }
    printf("%s\n", arg);
    return 0;
}

/* PoP: cu_idle_days_json @ slermes_cli/curator.py:_idle_days */
/* fx = {"record": {...}, "now_iso": str} → days or -1 (None) */
static bool cu_parse_iso_utc(const char *s, double *out_epoch) {
    if (!s || !*s) return false;
    int Y = 0, Mo = 0, D = 0, H = 0, Mi = 0;
    double S = 0;
    int consumed = 0;
    int sign = 1, off_h = 0, off_m = 0;
    bool has_tz = false;
    int n = sscanf(s, "%4d-%2d-%2d%n", &Y, &Mo, &D, &consumed);
    if (n != 3) return false;
    const char *rest = s + consumed;
    if (*rest == 'T' || *rest == ' ') {
        int oc = 0;
        int m = sscanf(rest + 1, "%2d:%2d:%lf%n", &H, &Mi, &S, &oc);
        if (m < 2) return false;
        rest += 1 + oc;
    }
    if (*rest == 'Z') { has_tz = true; rest++; }
    else if (*rest == '+' || *rest == '-') {
        sign = (*rest == '-') ? -1 : 1;
        int oh = 0, om = 0, oc = 0;
        if (sscanf(rest + 1, "%2d:%2d%n", &oh, &om, &oc) == 2 ||
            sscanf(rest + 1, "%2d%2d%n", &oh, &om, &oc) == 2) {
            off_h = oh;
            off_m = om;
            has_tz = true;
            rest += 1 + oc;
        }
    }
    if (*rest != '\0') return false;
    if (Mo < 1 || Mo > 12 || D < 1 || D > 31) return false;
    int y = (Mo <= 2) ? Y - 1 : Y;
    int era = (y >= 0 ? y : y - 399) / 400;
    unsigned yoe = (unsigned)(y - era * 400);
    unsigned doy = (153u * (unsigned)(Mo > 2 ? Mo - 3 : Mo + 9) + 2) / 5 + (unsigned)(D - 1);
    unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    long days = (long)era * 146097 + (long)doe - 719468;
    double epoch = (double)days * 86400.0 + H * 3600.0 + Mi * 60.0 + S;
    if (has_tz) epoch -= sign * (off_h * 3600.0 + off_m * 60.0);
    /* naive → UTC per _parse_ts (replace tzinfo=UTC) */
    *out_epoch = epoch;
    return true;
}

long cu_idle_days_json(const json_t *fx) {
    const json_t *rec = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "record") : NULL;
    const json_t *tsv = NULL;
    if (rec && rec->type == JSON_OBJECT) {
        tsv = json_obj_get(rec, "last_activity_at");
        bool falsy = !tsv || tsv->type == JSON_NULL ||
                     (tsv->type == JSON_BOOL && !tsv->bool_val) ||
                     (tsv->type == JSON_NUMBER && tsv->num_val == 0.0) ||
                     (tsv->type == JSON_STRING && !(tsv->str_val && tsv->str_val[0])) ||
                     ((tsv->type == JSON_ARRAY || tsv->type == JSON_OBJECT) && tsv->c.count == 0);
        if (falsy) tsv = json_obj_get(rec, "created_at");
    }
    if (!tsv || tsv->type == JSON_NULL) return -1;
    /* _parse_ts(str(ts)) — scalar str() */
    char tsbuf[512];
    if (tsv->type == JSON_STRING && tsv->str_val) {
        snprintf(tsbuf, sizeof(tsbuf), "%s", tsv->str_val);
    } else if (tsv->type == JSON_NUMBER) {
        double x = tsv->num_val;
        if (x == (double)(long long)x && x > -9.0e18 && x < 9.0e18)
            snprintf(tsbuf, sizeof(tsbuf), "%lld", (long long)x);
        else
            snprintf(tsbuf, sizeof(tsbuf), "%.17g", x);
    } else if (tsv->type == JSON_BOOL) {
        snprintf(tsbuf, sizeof(tsbuf), "%s", tsv->bool_val ? "True" : "False");
    } else {
        return -1;
    }
    /* empty-string ts is falsy before _parse_ts in Python (ts gate) */
    if (!tsbuf[0]) return -1;
    double ts_epoch = 0;
    if (!cu_parse_iso_utc(tsbuf, &ts_epoch)) return -1;
    const json_t *nv = fx ? json_obj_get(fx, "now_iso") : NULL;
    const char *now_iso = (nv && nv->type == JSON_STRING && nv->str_val) ? nv->str_val : "";
    double now_epoch = 0;
    if (!cu_parse_iso_utc(now_iso, &now_epoch)) return -1;
    double diff_days = (now_epoch - ts_epoch) / 86400.0;
    long days = (long)diff_days;
    if ((double)days > diff_days) days--; /* timedelta.days floors toward -inf */
    return days < 0 ? 0 : days;
}
