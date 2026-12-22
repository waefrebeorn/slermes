/*
 * slermes_identity.h — the single source of Slermes' own identity.
 *
 * Slermes is Slermes. Its name, display name and version live HERE and
 * nowhere else: the build (build/config.mk) may override SLERMES_VERSION /
 * SLERMES_RELEASE_DATE with -D flags, and the watercup runner does exactly
 * that for gate builds. Every other translation unit reads the macros from
 * this header instead of hardcoding a version string or reaching for a
 * SLERMES_* name.
 *
 * This header is deliberately dependency-free (no includes) so any TU can
 * include it without ordering hazards.
 */

#ifndef SLERMES_IDENTITY_H
#define SLERMES_IDENTITY_H

#define SLERMES_NAME "slermes"
#define SLERMES_DISPLAY_NAME "WuBu Slermes"

#ifndef SLERMES_VERSION_MAJOR
#define SLERMES_VERSION_MAJOR 0
#endif
#ifndef SLERMES_VERSION_MINOR
#define SLERMES_VERSION_MINOR 15
#endif
#ifndef SLERMES_VERSION_PATCH
#define SLERMES_VERSION_PATCH 1
#endif
#ifndef SLERMES_VERSION
#define SLERMES_VERSION "0.15.1-slermes"
#endif
#ifndef SLERMES_RELEASE_DATE
#define SLERMES_RELEASE_DATE "2026.5.29"
#endif

#endif /* SLERMES_IDENTITY_H */
