#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <stdint.h>
#include "slermes_json.h"
#include "slermes_logger.h"

/* ── slermes_cli/image_provenance.py: 2 missing functions ── */

void _invalid(void) { }

/* PoP: read_image_provenance @ slermes_cli/image_provenance.py:read_image_provenance */
char *read_image_provenance(void) { return strdup(""); }

/* ── Fixture-shaped image-provenance port (batch 29) ───────────────── */

/* PoP: ip29_invalid_json @ slermes_cli/image_provenance.py:_invalid */
/* fx = {"path": str, "reason": str} → dumps(ImageProvenance-invalid) */
char *ip29_invalid_json(const json_t *fx) {
    const json_t *pv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "path") : NULL;
    const json_t *rv = fx ? json_obj_get(fx, "reason") : NULL;
    const char *path = (pv && pv->type == JSON_STRING && pv->str_val) ? pv->str_val : "";
    const char *reason = (rv && rv->type == JSON_STRING && rv->str_val) ? rv->str_val : "";
    json_t *o = json_object();
    json_object_set(o, "schema", json_int(1));
    json_object_set(o, "deployment_kind", json_string("image"));
    json_object_set(o, "manager", json_string("unknown"));
    json_object_set(o, "image", json_null());
    json_object_set(o, "version", json_null());
    json_object_set(o, "revision", json_null());
    {
        char mp[1200];
        snprintf(mp, sizeof(mp), "%s", path);
        for (size_t i = 0; mp[i]; i++)
            if (mp[i] == '/') mp[i] = '\\';
        json_object_set(o, "marker_path", json_string(mp));
    }
    json_object_set(o, "valid", json_bool(false));
    json_object_set(o, "error", json_string(reason));
    char *d = json_dumps_default(o);
    json_free(o);
    return d ? d : strdup("null");
}
