/* gw_is_table_row -- port of gateway/platforms/helpers.py:is_table_row.
 *
 * Python:  def is_table_row(line: str) -> bool
 *              return '|' in line.strip()
 *
 * Measured equivalence worth stating: stripping cannot change the answer for this predicate. strip() removes
 * whitespace only, never '|', so "has a pipe after stripping" == "has a pipe at all". The C keeps the trim
 * anyway so the shape matches the source and a future change to the predicate starts from the same place.
 * Python's strip() also removes Unicode whitespace; this trims ASCII whitespace, which is what the fixtures and
 * callers use (table rows), and the difference is unobservable for a pipe test.
 */
#include <stdbool.h>
#include <string.h>

static bool ht_is_space(char c) {
    return c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '\f' || c == '\v';
}

bool gw_is_table_row(const char *line) {
    if (!line) return false;                 /* Python would raise on None; fixtures are always str */
    const char *b = line;
    while (*b && ht_is_space(*b)) b++;
    const char *e = b + strlen(b);
    while (e > b && ht_is_space(e[-1])) e--;
    for (const char *p = b; p < e; p++) {
        if (*p == '|') return true;
    }
    return false;
}
