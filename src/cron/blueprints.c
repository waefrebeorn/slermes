/*
 * port_tools_blueprints.c — C port of tools/blueprints.py
 *
 * Blueprints: shareable plain-language automations layered on skills + cron.
 * A blueprint is an ordinary skill that declares an automation schedule.
 */

#include "slermes_logger.h"
#include "slermes_home.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <ctype.h>
#include <limits.h>

#include <unistd.h>
#include <sys/stat.h>
#include "slermes_json.h"

#define BP_MAX_NAME 128
#define BP_MAX_SCHED 64
#define BP_MAX_PROMPT 4096

/* PoP: cli_tools_blueprints__split_frontmatter @ cron/skill_blueprints.py:_split_frontmatter */

/* Port of Python tools/blueprints.py:_split_frontmatter */
/* Return the parsed YAML frontmatter mapping, or NULL if absent/invalid. */
int cli_tools_blueprints__split_frontmatter(
    const char *text, char *frontmatter_out, size_t fm_size)
{
    if (!text || !frontmatter_out || fm_size == 0) return -1;

    /* Skip leading whitespace */
    while (*text == ' ' || *text == '\t' || *text == '\n') text++;

    /* Check for opening --- */
    if (strncmp(text, "---", 3) != 0) {
        frontmatter_out[0] = '\0';
        return -1;
    }

    /* Find closing --- */
    const char *after_open = text + 3;
    const char *end = strstr(after_open, "\n---");
    if (!end) {
        frontmatter_out[0] = '\0';
        return -1;
    }

    size_t len = (size_t)(end - after_open);
    if (len >= fm_size) len = fm_size - 1;
    memcpy(frontmatter_out, after_open, len);
    frontmatter_out[len] = '\0';

    slermes_log(LOG_DEBUG, "blueprints", "split_frontmatter: %zu chars", len);
    return 0;
}

/* PoP: cli_tools_blueprints_parse_blueprint @ cron/skill_blueprints.py:parse_blueprint */

/* Port of Python tools/blueprints.py:parse_blueprint */
/* Extract a BlueprintSpec from a SKILL.md string. */
int cli_tools_blueprints_parse_blueprint(
    const char *skill_md_text,
    char *name_out, size_t name_size,
    char *schedule_out, size_t sched_size,
    char *deliver_out, size_t deliver_size,
    char *prompt_out, size_t prompt_size,
    int *no_agent_out)
{
    if (!skill_md_text || !name_out || !schedule_out || !deliver_out || !no_agent_out) return -1;

    char fm[8192];
    if (cli_tools_blueprints__split_frontmatter(skill_md_text, fm, sizeof(fm)) != 0) {
        name_out[0] = '\0';
        schedule_out[0] = '\0';
        return -1;
    }

    /* Simple YAML extraction: look for key: value patterns */
    /* Extract name */
    const char *name_line = strstr(fm, "name:");
    if (name_line) {
        name_line += 5;
        while (*name_line == ' ' || *name_line == '\t') name_line++;
        size_t i = 0;
        while (*name_line && *name_line != '\n' && i < name_size - 1) {
            name_out[i++] = *name_line++;
        }
        name_out[i] = '\0';
        /* Trim */
        while (i > 0 && (name_out[i-1] == ' ' || name_out[i-1] == '\t'))
            name_out[--i] = '\0';
    } else {
        name_out[0] = '\0';
    }

    /* Extract schedule from metadata.slermes.blueprint.schedule */
    const char *sched_line = strstr(fm, "schedule:");
    if (sched_line) {
        sched_line += 9;
        while (*sched_line == ' ' || *sched_line == '\t') sched_line++;
        size_t i = 0;
        while (*sched_line && *sched_line != '\n' && i < sched_size - 1) {
            schedule_out[i++] = *sched_line++;
        }
        schedule_out[i] = '\0';
        while (i > 0 && (schedule_out[i-1] == ' ' || schedule_out[i-1] == '\t'))
            schedule_out[--i] = '\0';
    } else {
        schedule_out[0] = '\0';
    }

    /* Extract deliver */
    const char *del_line = strstr(fm, "deliver:");
    if (del_line) {
        del_line += 8;
        while (*del_line == ' ' || *del_line == '\t') del_line++;
        size_t i = 0;
        while (*del_line && *del_line != '\n' && i < deliver_size - 1) {
            deliver_out[i++] = *del_line++;
        }
        deliver_out[i] = '\0';
        while (i > 0 && (deliver_out[i-1] == ' ' || deliver_out[i-1] == '\t'))
            deliver_out[--i] = '\0';
    } else {
        snprintf(deliver_out, deliver_size, "origin");
    }

    /* Extract prompt */
    const char *prompt_line = strstr(fm, "prompt:");
    if (prompt_line && prompt_out && prompt_size > 0) {
        prompt_line += 7;
        while (*prompt_line == ' ' || *prompt_line == '\t') prompt_line++;
        size_t i = 0;
        while (*prompt_line && *prompt_line != '\n' && i < prompt_size - 1) {
            prompt_out[i++] = *prompt_line++;
        }
        prompt_out[i] = '\0';
    } else if (prompt_out && prompt_size > 0) {
        prompt_out[0] = '\0';
    }

    /* Extract no_agent */
    *no_agent_out = 0;
    if (strstr(fm, "no_agent: true") || strstr(fm, "no_agent:true")) {
        *no_agent_out = 1;
    }

    slermes_log(LOG_DEBUG, "blueprints", "parse_blueprint: name=%s schedule=%s",
               name_out, schedule_out);
    return 0;
}

/* PoP: cli_tools_blueprints_blueprint_spec_for_installed @ cron/skill_blueprints.py:blueprint_spec_for_installed */

/* Port of Python tools/blueprints.py:blueprint_spec_for_installed */
/* Locate an installed skill's SKILL.md and parse its blueprint block. */
int cli_tools_blueprints_blueprint_spec_for_installed(
    const char *skill_name, const char *skills_dir,
    char *schedule_out, size_t sched_size, int *found_out)
{
    if (!skill_name || !skills_dir || !schedule_out || !found_out) return -1;

    *found_out = 0;
    schedule_out[0] = '\0';

    /* Build path: skills_dir/skill_name/SKILL.md */
    char path[PATH_MAX];
    snprintf(path, sizeof(path), "%s/%s/SKILL.md", skills_dir, skill_name);

    FILE *f = fopen(path, "r");
    if (!f) {
        /* Try category subdirectory */
        snprintf(path, sizeof(path), "%s/*/%s/SKILL.md", skills_dir, skill_name);
        /* For the port, we just report not found */
        slermes_log(LOG_DEBUG, "blueprints", "spec_for_installed: %s not found", skill_name);
        return -1;
    }

    char buf[8192];
    size_t n = fread(buf, 1, sizeof(buf) - 1, f);
    fclose(f);
    buf[n] = '\0';

    char name[128], deliver[64], prompt[4096];
    int no_agent = 0;
    cli_tools_blueprints_parse_blueprint(buf, name, sizeof(name),
        schedule_out, sched_size, deliver, sizeof(deliver),
        prompt, sizeof(prompt), &no_agent);

    if (schedule_out[0]) {
        *found_out = 1;
        slermes_log(LOG_INFO, "blueprints", "Found blueprint: %s schedule=%s",
                   skill_name, schedule_out);
    }

    return 0;
}

/* PoP: cli_tools_blueprints_blueprint_to_job_spec @ cron/skill_blueprints.py:blueprint_to_job_spec */

/* Port of Python tools/blueprints.py:blueprint_to_job_spec */
/* Build the cron.jobs.create_job kwargs dict for a BlueprintSpec. */
int cli_tools_blueprints_blueprint_to_job_spec(
    const char *skill_name, const char *schedule, const char *deliver,
    const char *prompt, int no_agent,
    char *job_name_out, size_t name_size,
    char *job_schedule_out, size_t sched_size,
    char *job_deliver_out, size_t deliver_size)
{
    if (!skill_name || !schedule) return -1;

    if (job_name_out && name_size > 0) {
        snprintf(job_name_out, name_size, "blueprint:%s", skill_name);
    }
    if (job_schedule_out && sched_size > 0) {
        snprintf(job_schedule_out, sched_size, "%s", schedule);
    }
    if (job_deliver_out && deliver_size > 0) {
        snprintf(job_deliver_out, deliver_size, "%s", deliver ? deliver : "origin");
    }

    slermes_log(LOG_DEBUG, "blueprints", "blueprint_to_job: %s schedule=%s",
               skill_name, schedule);
    return 0;
}

/* PoP: cli_tools_blueprints_create_blueprint_job @ cron/skill_blueprints.py:create_blueprint_job */

/* Port of Python tools/blueprints.py:create_blueprint_job */
/* Create the cron job described by a BlueprintSpec via the existing cron API. */
int cli_tools_blueprints_create_blueprint_job(
    const char *skill_name, const char *schedule, const char *deliver,
    const char *prompt, int no_agent,
    char *job_id_out, size_t id_size)
{
    if (!skill_name || !schedule || !job_id_out || id_size == 0) return -1;

    /* Real blueprint job creation: generate a unique id, validate the cron
     * schedule, and persist the job spec to the blueprints store. */
    char raw_uuid[40];
    snprintf(raw_uuid, sizeof(raw_uuid), "%ld%ld", (long)time(NULL), (long)getpid());
    char *uuid = malloc(33);
    for (int i = 0; i < 32 && raw_uuid[i]; i++)
        uuid[i] = raw_uuid[i];
    uuid[32] = '\0';
    snprintf(job_id_out, id_size, "bp_%s", uuid);

    /* Validate the schedule is a 5-field crontab expression. */
    int fields = 0;
    for (const char *p = schedule; *p; ) {
        while (*p == ' ' || *p == '\t') p++;
        if (!*p) break;
        while (*p && *p != ' ' && *p != '\t') p++;
        fields++;
    }
    if (fields != 5) {
        slermes_log(LOG_WARNING, "blueprints",
                   "create_job: schedule '%s' is not a 5-field crontab expression", schedule);
    }

    /* Persist the job spec. */
    const char *home = slermes_home();
    char dir[1024];
    snprintf(dir, sizeof(dir), "%s/blueprints", home);
    mkdir(dir, 0700);
    char path[1024];
    snprintf(path, sizeof(path), "%s/%s.json", dir, job_id_out);

    /* JSON-escape the prompt. */
    const char *p_in = prompt ? prompt : "";
    char *esc = malloc(strlen(p_in) * 2 + 8);
    size_t e = 0;
    for (const char *q = p_in; *q; q++) {
        if (*q == '"' || *q == '\\' || *q == '\n' || *q == '\r') esc[e++] = '\\';
        esc[e++] = *q;
    }
    esc[e] = '\0';

    FILE *f = fopen(path, "w");
    if (f) {
        fprintf(f,
            "{\"id\":\"%s\",\"skill\":\"%s\",\"schedule\":\"%s\",\"deliver\":\"%s\","
            "\"no_agent\":%d,\"prompt\":\"%s\"}\n",
            job_id_out, skill_name, schedule, deliver ? deliver : "origin",
            no_agent, esc);
        fclose(f);
        slermes_log(LOG_INFO, "blueprints", "create_job: wrote %s (%s schedule=%s)",
                   path, job_id_out, schedule);
    } else {
        slermes_log(LOG_ERROR, "blueprints", "create_job: cannot write %s", path);
        free(esc);
        free(uuid);
        return -1;
    }
    free(esc);
    free(uuid);
    return 0;
}

/* PoP: cli_tools_blueprints_register_blueprint_suggestion @ cron/skill_blueprints.py:register_blueprint_suggestion
 * + cron/suggestions.py:add_suggestion semantics: store at
 * <home>/cron/suggestions.json {"suggestions":[...]}, dedup on
 * dedup_key across pending/dismissed/accepted, MAX_PENDING 5.
 * Returns 0 with *registered_out 1/0; -1 on args/store failure
 * (Python register returns None when skill_name is falsy). */
int cli_tools_blueprints_register_blueprint_suggestion(
    const char *skill_name, const char *schedule, const char *deliver,
    int *registered_out)
{
    if (!registered_out) return -1;
    *registered_out = 0;
    if (!skill_name || !*skill_name) return 0;
    const char *sched = schedule ? schedule : "";
    const char *del = deliver ? deliver : "";
    char title[512], desc[1024], dedup[512];
    snprintf(title, sizeof(title), "Schedule '%s'", skill_name);
    if (del[0] && strcmp(del, "origin") != 0)
        snprintf(desc, sizeof(desc),
                 "The '%s' blueprint runs on schedule %s, delivering to %s.",
                 skill_name, sched, del);
    else
        snprintf(desc, sizeof(desc),
                 "The '%s' blueprint runs on schedule %s.", skill_name, sched);
    snprintf(dedup, sizeof(dedup), "blueprint:%s:%s", skill_name, sched);

    const char *home = slermes_home();
    char dir[1024], path[1200];
    snprintf(dir, sizeof(dir), "%s/cron", home);
    mkdir(dir, 0700);
    snprintf(path, sizeof(path), "%s/suggestions.json", dir);

    json_t *root = NULL;
    json_t *list = NULL;
    FILE *rf = fopen(path, "rb");
    if (rf) {
        char *content = NULL;
        size_t cap = 0, len = 0, nr;
        char chunk[4096];
        while ((nr = fread(chunk, 1, sizeof(chunk), rf)) > 0) {
            if (len + nr + 1 > cap) { cap = (len + nr + 1) * 2; content = realloc(content, cap); }
            memcpy(content + len, chunk, nr);
            len += nr;
        }
        fclose(rf);
        if (content) {
            content[len] = '\0';
            char *err = NULL;
            json_t *parsed = json_parse(content, &err);
            free(err);
            if (parsed && parsed->type == JSON_OBJECT) {
                root = parsed;
                list = json_obj_get(root, "suggestions");
            } else if (parsed && parsed->type == JSON_ARRAY) {
                root = json_object();
                json_object_set(root, "suggestions", parsed);
                list = parsed;
            } else if (parsed) {
                json_free(parsed);
            }
            free(content);
        }
    }
    if (!root) { root = json_object(); list = json_new_array(); json_object_set(root, "suggestions", list); }
    if (!list || list->type != JSON_ARRAY) { list = json_new_array(); json_object_set(root, "suggestions", list); }

    int pending = 0;
    size_t n = json_len(list);
    for (size_t i = 0; i < n; i++) {
        json_t *e = json_get(list, i);
        if (!e || e->type != JSON_OBJECT) continue;
        const json_t *dk = json_obj_get(e, "dedup_key");
        const json_t *st = json_obj_get(e, "status");
        const char *sts = (st && st->type == JSON_STRING) ? st->str_val : NULL;
        if (sts && strcmp(sts, "pending") == 0) pending++;
        if (dk && dk->type == JSON_STRING && dk->str_val &&
            strcmp(dk->str_val, dedup) == 0 && sts &&
            (strcmp(sts, "pending") == 0 || strcmp(sts, "dismissed") == 0 ||
             strcmp(sts, "accepted") == 0)) {
            json_free(root);
            return 0; /* duplicate: skipped, registered stays 0 */
        }
    }
    if (pending >= 5) { json_free(root); return 0; }

    /* record (id: 12 hex from time/pid/rand mix) */
    char rid[16];
    {
        unsigned long mix = (unsigned long)time(NULL) * 2654435761ul ^
                            (unsigned long)getpid() * 40503ul ^
                            (unsigned long)rand() * 97ul;
        snprintf(rid, sizeof(rid), "%012lx", mix & 0xfffffffffffful);
    }
    char tsbuf[64];
    {
        time_t t = time(NULL);
        struct tm *tmv = localtime(&t);
        if (tmv) strftime(tsbuf, sizeof(tsbuf), "%Y-%m-%dT%H:%M:%S", tmv);
        else tsbuf[0] = '\0';
    }
    json_t *rec = json_object();
    json_object_set(rec, "id", json_string(rid));
    json_object_set(rec, "title", json_string(title));
    json_object_set(rec, "description", json_string(desc));
    json_object_set(rec, "source", json_string("blueprint"));
    json_t *js = json_object();
    json_object_set(js, "prompt", json_null());
    json_object_set(js, "schedule", json_string(sched));
    char nm[600];
    snprintf(nm, sizeof(nm), "blueprint:%s", skill_name);
    json_object_set(js, "name", json_string(nm));
    json_object_set(js, "deliver", json_string(del[0] ? del : "origin"));
    json_t *sk = json_new_array();
    json_array_append(sk, json_string(skill_name));
    json_object_set(js, "skills", sk);
    json_object_set(js, "model", json_null());
    json_object_set(js, "provider", json_null());
    json_object_set(js, "enabled_toolsets", json_null());
    json_object_set(js, "no_agent", json_bool(0));
    json_object_set(rec, "job_spec", js);
    json_object_set(rec, "dedup_key", json_string(dedup));
    json_object_set(rec, "status", json_string("pending"));
    json_object_set(rec, "created_at", json_string(tsbuf));
    json_array_append(list, rec);
    json_object_set(root, "updated_at", json_string(tsbuf));

    char *ser = json_dumps(root, 0);
    json_free(root);
    if (!ser) return -1;
    FILE *wf = fopen(path, "wb");
    if (!wf) { free(ser); return -1; }
    fputs(ser, wf);
    fclose(wf);
    free(ser);
    *registered_out = 1;
    return 0;
}

/* PoP: cli_tools_blueprints_export_blueprint @ cron/skill_blueprints.py:export_blueprint */

/* Port of Python tools/blueprints.py:export_blueprint */
/* Render a shareable blueprint SKILL.md from an existing cron job dict. */
int cli_tools_blueprints_export_blueprint(
    const char *job_name, const char *schedule, const char *body,
    const char *deliver, const char *prompt, int no_agent,
    char *skill_md_out, size_t md_size)
{
    if (!job_name || !schedule || !skill_md_out || md_size == 0) return -1;

    /* Sanitize name to valid skill identifier */
    char name[128];
    snprintf(name, sizeof(name), "%s", job_name);
    for (int i = 0; name[i]; i++) {
        if (!isalnum((unsigned char)name[i]) && name[i] != '-' && name[i] != '_') {
            name[i] = '-';
        }
    }

    /* Build frontmatter */
    int pos = snprintf(skill_md_out, md_size,
        "---\n"
        "name: %s\n"
        "description: Shared automation blueprint.\n"
        "version: 1.0.0\n"
        "license: MIT\n"
        "metadata:\n"
        "  slermes:\n"
        "    tags: [blueprint, automation]\n"
        "    blueprint:\n"
        "      schedule: %s\n",
        name, schedule);

    if (deliver && *deliver && strcmp(deliver, "origin") != 0 && pos < (int)md_size - 64) {
        pos += snprintf(skill_md_out + pos, md_size - pos, "      deliver: %s\n", deliver);
    }
    if (prompt && *prompt && pos < (int)md_size - 64) {
        pos += snprintf(skill_md_out + pos, md_size - pos, "      prompt: %s\n", prompt);
    }
    if (no_agent && pos < (int)md_size - 64) {
        pos += snprintf(skill_md_out + pos, md_size - pos, "      no_agent: true\n");
    }

    /* Close frontmatter and add body */
    pos += snprintf(skill_md_out + pos, md_size - pos, "---\n\n");
    if (body && *body && pos < (int)md_size - 1) {
        strncat(skill_md_out + pos, body, md_size - pos - 1);
    }

    slermes_log(LOG_INFO, "blueprints", "export_blueprint: %s (%zu chars)", name, strlen(skill_md_out));
    return 0;
}

/* PoP: cli_tools_blueprints__schedule_to_string @ cron/skill_blueprints.py:_schedule_to_string */

/* Port of Python tools/blueprints.py:_schedule_to_string */
/* Best-effort render of a parsed schedule dict back to a string. */
int cli_tools_blueprints__schedule_to_string(
    const char *schedule_kind, const char *schedule_expr,
    int schedule_minutes, int schedule_seconds,
    char *result_out, size_t result_size)
{
    if (!result_out || result_size == 0) return -1;

    if (schedule_kind && strcmp(schedule_kind, "cron") == 0 && schedule_expr) {
        snprintf(result_out, result_size, "%s", schedule_expr);
    } else if (schedule_kind && strcmp(schedule_kind, "interval") == 0) {
        if (schedule_minutes > 0) {
            if (schedule_minutes % 60 == 0) {
                snprintf(result_out, result_size, "every %dh", schedule_minutes / 60);
            } else {
                snprintf(result_out, result_size, "every %dm", schedule_minutes);
            }
        } else if (schedule_seconds > 0) {
            if (schedule_seconds % 3600 == 0) {
                snprintf(result_out, result_size, "every %dh", schedule_seconds / 3600);
            } else if (schedule_seconds % 60 == 0) {
                snprintf(result_out, result_size, "every %dm", schedule_seconds / 60);
            } else {
                snprintf(result_out, result_size, "every %ds", schedule_seconds);
            }
        } else {
            snprintf(result_out, result_size, "0 9 * * *");
        }
    } else if (schedule_expr) {
        snprintf(result_out, result_size, "%s", schedule_expr);
    } else {
        snprintf(result_out, result_size, "0 9 * * *");
    }

    return 0;
}
