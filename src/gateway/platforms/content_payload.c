#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "json.h"
#include "content_payload.h"

/* Port of Python gateway/platforms/api_server.py:_content_has_visible_payload().
 *
 * Python:  str  -> bool(content.strip())
 *          list -> True when any dict part is an image part, or a text part whose "text" is non-blank.
 *
 * The previous body was `return content && content[0] != '\0';` -- it ignored the strip, so a turn of spaces
 * counted as visible payload, and it ignored the list branch entirely, so an image-only turn was rejected. The C
 * receives the content already serialised, so a string that parses as a JSON array takes the list path and
 * anything else is treated as text, which is exactly how the Python branches divide.
 */
bool apicp_hv_is_space(char c) {
    return c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '\f' || c == '\v';
}

bool apicp_hv_nonempty(const char *s) {
    if (!s) return false;
    for (; *s; s++) if (!apicp_hv_is_space(*s)) return true;
    return false;
}

/* str(part.get("type") or "").strip().lower() */
static void apicp_hv_part_type(const json_t *part, char *out, size_t cap) {
    const char *raw = json_get_str(part, "type", "");
    if (!raw) raw = "";
    while (*raw && apicp_hv_is_space(*raw)) raw++;
    size_t n = strlen(raw);
    while (n && apicp_hv_is_space(raw[n - 1])) n--;
    if (n >= cap) n = cap ? cap - 1 : 0;
    for (size_t i = 0; i < n; i++) out[i] = (char)tolower((unsigned char)raw[i]);
    if (cap) out[n] = 0;
}

bool apicp_hv_type_is(const char *t, const char *a, const char *b) {
    return strcmp(t, a) == 0 || strcmp(t, b) == 0;
}

bool apicp_content_has_visible_payload(const char *content) {
    if (!content) return false;
    const char *p = content;
    while (*p && apicp_hv_is_space(*p)) p++;
    if (*p == '[' || *p == '{') {
        /* A JSON container that is not an array is a dict: Python returns False for a dict, and the C cannot see
         * the caller's type, so the serialised shape stands in for it. */
        json_t *arr = json_parse(content, NULL);
        if (!arr) return false;
        bool visible = false;
        if (arr->type == JSON_ARRAY) {
            size_t n = arr->c.count;
            for (size_t i = 0; i < n && !visible; i++) {
                json_t *part = arr->c.items[i];
                if (!part || part->type != JSON_OBJECT) continue;
                char t[64];
                apicp_hv_part_type(part, t, sizeof t);
                if (apicp_hv_type_is(t, "image_url", "input_image")) {
                    visible = true;                 /* image parts count without any text */
                } else if (apicp_hv_type_is(t, "text", "input_text") || strcmp(t, "output_text") == 0) {
                    if (apicp_hv_nonempty(json_get_str(part, "text", ""))) visible = true;
                }
            }
        }
        json_free(arr);
        return visible;
    }
    return apicp_hv_nonempty(content);
}
