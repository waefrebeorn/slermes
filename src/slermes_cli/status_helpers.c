/*
 * port_status_helpers.c
 *
 * Faithful C11 port of the PURE helper from slermes_cli/status.py:
 *   _format_iso_timestamp  ->  sta_format_iso_timestamp
 *
 * Converts an ISO-8601 timestamp string to the local timezone and formats
 * it as "%Y-%m-%d %H:%M:%S %Z". Pure datetime logic -- no I/O, no
 * network, no env/catalog reads. Carries its PoP annotation.
 *
 * Behaviour (mirrors the Python exactly):
 *   - non-string or empty/whitespace value  -> "(unknown)"
 *   - trailing "Z" is normalized to "+00:00"
 *   - naive timestamps (no offset) are assumed UTC
 *   - unparseable -> returns the original string unchanged
 */

#include <string.h>
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
/* Declared in src/agent/redact_ports.c. */
extern char *red_mask_secret(const char *secret, long head, long tail);
#include "port_slermes_cli_timefmt.h"
#include "slermes_yaml.h"
#include "port_slermes_cli_timefmt.h"  /* tf_relative_time */
#include "agent_estop.h"           /* estop_paused_reply            */

/* PoP: port @ slermes_cli/status.py:_format_relative_ts */
/* Format an epoch timestamp as a short relative age, delegating to the
 * portable timefmt port (mirrors Python: relative_time(ts)). */
char *sta_format_relative_ts(double ts)
{
    return tf_relative_time(ts);
}

/* PoP: estop_paused_reply @ slermes_cli/status.py:_estop_status_line */
/* One-line pause banner for `slermes status`, or NULL when not paused.
 * Cheap: delegates to estop_paused_reply() (single stat on the sentinel). */
char *sta_estop_status_line(void)
{
    return estop_paused_reply();
}

/* PoP: sta_format_iso_timestamp @ slermes_cli/status_auth.py:_format_iso_timestamp */
void sta_format_iso_timestamp(const char *value, char out[64])
{
    out[0] = '\0';
    if (!value || !*value) { strcpy(out, "(unknown)"); return; }

    const char *orig = value;   /* Python echoes the original on parse failure */

    /* strip leading/trailing whitespace */
    while (*value == ' ' || *value == '\t') value++;
    char buf[64];
    size_t n = 0;
    for (; *value && n < sizeof(buf) - 1; value++) buf[n++] = *value;
    buf[n] = '\0';
    while (n > 0 && (buf[n-1] == ' ' || buf[n-1] == '\t')) buf[--n] = '\0';
    if (n == 0) { strcpy(out, "(unknown)"); return; }

    /* normalize trailing Z -> +00:00 */
    if (n > 0 && buf[n-1] == 'Z') {
        if (n + 5 < sizeof(buf)) {
            buf[n-1] = '+'; buf[n] = '0'; buf[n+1] = '0';
            buf[n+2] = ':'; buf[n+3] = '0'; buf[n+4] = '0';
            buf[n+5] = '\0'; n += 5;
        }
    }

    /* parse YYYY-MM-DD [T| ] HH:MM[:SS] [+HH:MM | -HH:MM] */
    int Y = 0, M = 0, D = 0, h = 0, m = 0, s = 0;
    int off_sign = 0, off_h = 0, off_m = 0;

    if (sscanf(buf, "%d-%d-%d", &Y, &M, &D) != 3) { strcpy(out, orig); return; }

    /* locate the time substring (after the date, past a T or space) */
    char *ts = NULL;
    for (char *q = buf; *q; q++) {
        if ((*q == 'T' || *q == ' ') && isdigit((unsigned char)*(q+1))) { ts = q + 1; break; }
    }
    if (ts) sscanf(ts, "%d:%d:%d", &h, &m, &s);

    /* locate the offset (last standalone + or - after the date part) */
    char *off = NULL;
    for (char *q = buf + 4; *q; q++) {
        if ((*q == '+' || *q == '-') &&
            (isdigit((unsigned char)*(q+1)) || (isdigit((unsigned char)*(q+1)) && *(q+2) == ':')))
            off = q;
    }
    if (off && sscanf(off, "%c%d:%d", (char*)&off_sign, &off_h, &off_m) >= 3) {
        /* parsed */
    } else {
        off_sign = 0; off_h = 0; off_m = 0;
    }

    struct tm tm;
    memset(&tm, 0, sizeof(tm));
    tm.tm_year = Y - 1900;
    tm.tm_mon  = M - 1;
    tm.tm_mday = D;
    tm.tm_hour = h;
    tm.tm_min  = m;
    tm.tm_sec  = s;
    tm.tm_isdst = -1;

    /* epoch assuming this wall-clock is UTC, then subtract the offset.
     * naive / Z => offset seconds == 0 => treated as UTC. */
    time_t epoch = timegm(&tm);
    if (epoch == (time_t)-1) { strcpy(out, orig); return; }
    int off_secs = (off_sign == '-')
        ? -(off_h * 3600 + off_m * 60)
        :  (off_h * 3600 + off_m * 60);
    epoch -= off_secs;

    struct tm local;
    localtime_r(&epoch, &local);
    strftime(out, 64, "%Y-%m-%d %H:%M:%S %Z", &local);
}

/* ------------------------------------------------------------------ */
/* Provider/model label helpers (slermes_cli/status.py)               */
/* ------------------------------------------------------------------ */

/* Parse config.yaml minimally and return the model.default / model.name /
 * model.provider string into out (caller provides >=256 bytes). Returns the
 * populated out, or "(not set)"/"(auto)" on missing values. Used by the two
 * label helpers below so they stay pure (config passed implicitly via the
 * file, mirroring Python's config dict). */
static const char *sta_load_config_str(const char *path, char *out, size_t outsz)
{
    out[0] = '\0';
    const char *home = getenv("SLERMES_HOME");
    if (!home || !home[0]) home = getenv("HOME");
    if (!home) return out;
    char cfgpath[1024];
    snprintf(cfgpath, sizeof(cfgpath), "%s/.slermes/config.yaml", home);
    char *err = NULL;
    yaml_doc_t *doc = yaml_parse_file(cfgpath, &err);
    if (err) { free(err); return out; }
    if (!doc) return out;
    const char *v = yaml_get_string(doc, path);
    if (v && *v) snprintf(out, outsz, "%s", v);
    yaml_free(doc);
    return out;
}

/* PoP: sta_configured_model_label @ slermes_cli/status.py:_configured_model_label */
/* Return the configured default model from config.yaml. */
void sta_configured_model_label(char out[256])
{
    char def[256], name[256];
    sta_load_config_str("model.default", def, sizeof(def));
    sta_load_config_str("model.name", name, sizeof(name));
    const char *model = def[0] ? def : (name[0] ? name : "");
    if (!*model) { strcpy(out, "(not set)"); return; }
    snprintf(out, 256, "%s", model);
}

/* PoP: sta_effective_provider_label @ slermes_cli/status.py:_effective_provider_label */
/* Return the provider label matching current CLI config resolution.
 * Mirrors the Python: take model.provider (the effective provider in C),
 * then apply the openrouter + OPENAI_BASE_URL -> custom rule. */
void sta_effective_provider_label(char out[256])
{
    char prov[256];
    sta_load_config_str("model.provider", prov, sizeof(prov));
    const char *effective = prov[0] ? prov : "auto";

    if (strcmp(effective, "openrouter") == 0 && getenv("OPENAI_BASE_URL"))
        effective = "custom";

    /* provider_label(): capitalize first letter for display. */
    if (!*effective) { strcpy(out, "(auto)"); return; }
    char label[256];
    snprintf(label, sizeof(label), "%s", effective);
    label[0] = (char)toupper((unsigned char)label[0]);
    snprintf(out, 256, "%s", label);
}

/* NOTE: sta_format_relative_ts is defined once above (lines 28-34, PoP
 * @ slermes_cli/status.py:_format_relative_ts). The duplicate definition
 * from the rebase merge (sibling commit) was removed here. */

/* PoP: check_mark @ slermes_cli/status.py:check_mark */

/* stdout is a terminal? Colour is a display concern: when the output is redirected
 * (pipes, files, the water-cup harness) the Python side emits plain text. */
static int sh_stdout_is_tty(void) {
#if defined(_WIN32)
    extern int _isatty(int);
    return _isatty(1);
#else
    extern int isatty(int);
    return isatty(1);
#endif
}

char *slermes_cli_status_check_mark(int ok) {
    /* Python: color("✓", GREEN) / color("✗", RED) -- and color() honours NO_COLOR
     * and the stdout-tty test. Returning the escape sequences unconditionally made
     * this function answer the same bytes whether or not colour was enabled, which
     * is how a status glyph ends up with ANSI codes embedded in a log file or a
     * piped report. */
    const char *mark = ok ? "\u2713" : "\u2717";
    const char *no_color = getenv("NO_COLOR");
    int colored = (no_color == NULL || *no_color == '\0') && sh_stdout_is_tty();
    if (!colored)
        return strdup(mark);
    char buf[32];
    snprintf(buf, sizeof buf, "\033[%dm%s\033[0m", ok ? 32 : 31, mark);
    return strdup(buf);
}

/* PoP: redact_key @ slermes_cli/config.py:redact_key */
char *slermes_cli_status_redact_key(const char *key) {
    /* Thin wrapper over mask_secret. Preserves "(not set)" placeholder
     * in dim color to match slermes config output. */
    if (!key || !*key)
        return strdup("\033[2m(not set)\033[0m");
    return red_mask_secret(key, 6, 4);
}
