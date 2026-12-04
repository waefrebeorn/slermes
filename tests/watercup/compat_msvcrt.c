/* The prebuilt OpenSSL in winlibs/extra-libs was built against msvcrt, so its objects
 * reference the import pointer __imp__vsnprintf, which a mingw-w64 ucrt runtime does not
 * export. A data symbol with the same name, pointing at our vsnprintf, satisfies those
 * references; nothing else in that archive needs the legacy CRT. */
#include <stdarg.h>
#include <stdio.h>
#include <stddef.h>

int (*__imp__vsnprintf)(char *, size_t, const char *, va_list) = vsnprintf;
