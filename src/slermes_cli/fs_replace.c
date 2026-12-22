/* fs_replace.c -- os.replace for the C port.
 *
 * POSIX rename() atomically replaces an existing destination. Windows/MinGW
 * rename() FAILS with EEXIST instead, so every atomic-write path in this tree
 * (temp file + rename) silently kept the STALE file after its first write: a
 * config edit, a cache refresh or a state update reported success and then read
 * back the old contents. Python's os.replace overwrites on every platform.
 *
 * Kept in its own translation unit so one definition serves every caller and
 * the symbol is easy to spot in the link line.
 */
#include <stdio.h>

#include "port_utils_ports.h"
#include "path.h"

int util_rename_replace(const char *src, const char *dst) {
    /* ONE implementation: lib/libpath/path.c:path_rename_replace does the real
     * work (POSIX rename, MoveFileExA(REPLACE_EXISTING) on Windows). The old
     * remove-then-rename here also served as a second, subtly different copy of
     * the same idea. */
    return path_rename_replace(src, dst);
}
