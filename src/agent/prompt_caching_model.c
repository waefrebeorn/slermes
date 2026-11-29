/* pc_flat_model -- port of agent/prompt_caching.py:_flat_model.
 *
 * Python:  (model or "").strip().rsplit("/", 1)[-1].lower()
 *
 * rsplit("/", 1)[-1] is "everything after the LAST slash", and takes the whole string when there is no slash.
 * Order matters: strip first, then split, then lower -- "  Vendor/Model  " strips to "Vendor/Model", splits to
 * "Model", lowers to "model". Trimming after the split would leave "Model  " lowercased with its spaces intact.
 * A null model becomes "" (Python's "(model or "")"), not an error.
 */
#include <ctype.h>
#include <stddef.h>
#include <string.h>

const char *pc_flat_model(const char *model, char *out, size_t cap) {
    const char *s = model ? model : "";
    while (*s == ' ' || *s == '\t' || *s == '\n' || *s == '\r' || *s == '\f' || *s == '\v') s++;
    const char *e = s + strlen(s);
    while (e > s && (e[-1] == ' ' || e[-1] == '\t' || e[-1] == '\n' || e[-1] == '\r' ||
                     e[-1] == '\f' || e[-1] == '\v')) e--;
    const char *start = s;
    for (const char *p = s; p < e; p++) {
        if (*p == '/') start = p + 1;
    }
    size_t n = (size_t)(e - start);
    if (n + 1 > cap) n = cap ? cap - 1 : 0;
    for (size_t i = 0; i < n; i++) out[i] = (char)tolower((unsigned char)start[i]);
    if (cap) out[n] = 0;
    return out;
}
