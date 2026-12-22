/* slermes_scheduler_delivery_unloaded.h — C11 port of cron/scheduler_delivery_unloaded.py.
 *
 * Reference: cron/scheduler_delivery_unloaded.py (97 lines, 7 defs). Cron destinations whose platform
 * plugin is not loaded in the served profile: a home channel saved in config.yaml that ``all``/``origin``
 * cannot reach, and a platform that left core, whose ref is read with the primary's parser (else a generic
 * ``chat[:thread]`` split) and named with its install command.
 *
 * SEAM MODEL (identical to the one src/cron/scheduler_delivery_flow2.c uses):
 * every lazy import of the reference (slermes_cli.left_core_migration.homes._merged_platform_block,
 * slermes_constants.get_slermes_home, gateway.config_loader.platform_blocks,
 * gateway.platform_registry.platform_registry, slermes_cli.left_core_migration.LEFT_CORE,
 * slermes_cli.left_core_migration.platform_install_hint, gateway.outbound.targets.entry_parsed_target /
 * validated_target, gateway.platform_registry.snapshot_registration,
 * slermes_constants.get_default_slermes_root / slermes_home_key, and the late-bound
 * cron.scheduler_delivery._iter_home_target_platforms) is ONE seam call: sdu_seam_t.call(io, name, args).
 * The seam appends `name` to io->trace and returns a scripted result; the recorder is the area's own
 * (tests/oracle_*_scheduler_delivery_*.py) — there is exactly ONE seam recorder per area, and the flow2
 * area keeps its own sd2_io_t: the layouts are byte-identical (four pointers), asserted in
 * src/cron/scheduler_delivery_flow2.c, so flow2 calls these functions directly with a cast.
 *
 * The reference's module constants that are NOT calls (``_CORE_HOME_PLATFORMS`` and the delivery module's
 * ``_KNOWN_DELIVERY_PLATFORMS`` / ``_NON_PUSH_ORIGIN_PLATFORMS``) are baked here with the live values
 * (cron/scheduler_delivery.py:33,38 -> {"webhook"} / {"api_server"}) and can be overridden through
 * sdu_set_delivery_platform_sets() — the bundle cannot read Python module globals, and inventing a seam
 * for a constant would put a token in the trace that the reference never records.
 *
 * A seam that RAISES has no exception channel in C: the ported defs read its absent value (an empty
 * ``home_channel`` / the generic remedy) instead of propagating. Those arms are unreachable for these
 * seams in the harness; they are deliberately not fabricated.
 */
#ifndef SLERMES_SCHEDULER_DELIVERY_UNLOADED_H
#define SLERMES_SCHEDULER_DELIVERY_UNLOADED_H

#include <stdbool.h>
#include <stddef.h>
#include "slermes_json.h"

/* The area's seam recorder. Structurally identical to sd2_io_t (flow2's) so one recorder serves both. */
typedef struct sdu_io_t {
    json_t *(*call)(struct sdu_io_t *io, const char *name, json_t *args);
    json_t *trace;
    json_t *state;
    void   *ctx;
} sdu_io_t;

/* ── seam names (verbatim call targets of cron/scheduler_delivery_unloaded.py) ────────────────────────
 * get_slermes_home            slermes_constants.get_slermes_home()
 * merged_platform_block      slermes_cli.left_core_migration.homes._merged_platform_block(home, name)
 * LEFT_CORE                  frozenset(f.platform for f in slermes_cli.left_core_migration.LEFT_CORE)
 * platform_blocks            gateway.config_loader.platform_blocks(home, also=moved)
 * iter_home_target_platforms cron.scheduler_delivery._iter_home_target_platforms()
 * platform_registry_get      gateway.platform_registry.platform_registry.get(name)
 * platform_install_hint      slermes_cli.left_core_migration.platform_install_hint(name)
 * get_default_slermes_root    slermes_constants.get_default_slermes_root()
 * slermes_home_key            slermes_constants.slermes_home_key(root)
 * snapshot_registration      gateway.platform_registry.platform_registry.snapshot_registration(key, scope=..)
 * entry_parsed_target        gateway.outbound.targets.entry_parsed_target(entry, key, ref)
 * validated_target           gateway.outbound.targets.validated_target(entry, key, ref, chat, thread)
 */

/* _saved_home_channel(): the saved home_channel dict (chat_id/thread_id), {} when none. Caller owns. */
json_t *sdu_saved_home_channel(sdu_io_t *io, const char *platform_name);

/* _unloaded_home_platforms(): JSON array of platform names with a saved home no loaded plugin registers. */
json_t *sdu_unloaded_home_platforms(sdu_io_t *io);

/* _unloaded_home_error(): malloc'd job-result text. Never NULL. */
char *sdu_unloaded_home_error(sdu_io_t *io, const char *platform_name);

/* _note_unloaded_homes(names, skipped): append each name's error to *skipped* once (skipped may be NULL). */
void sdu_note_unloaded_homes(sdu_io_t *io, json_t *names, json_t *skipped);

/* moved_platform_hint(): the install-hint JSON string for a moved, unloaded platform ("" when loaded),
 * or JSON null when the hint seam itself answered None — Python returns that value verbatim and the
 * reference's callers interpolate it, which renders "None". Caller owns. */
json_t *sdu_moved_platform_hint(sdu_io_t *io, const char *platform_name);

/* _primary_registration(): the primary's loaded PlatformEntry (opaque), or JSON null. Caller owns. */
json_t *sdu_primary_registration(sdu_io_t *io, const char *platform_key);

/* _moved_platform_ref(): [chat_id, thread_id, error] for a moved platform's ref. Caller owns. */
json_t *sdu_moved_platform_ref(sdu_io_t *io, const char *platform_key, const char *ref);

/* Override the baked set of core-owned / non-push delivery platforms (NULL restores the defaults). */
void sdu_set_delivery_platform_sets(const char *const *known, size_t n_known,
                                    const char *const *non_push, size_t n_non_push);

#endif /* SLERMES_SCHEDULER_DELIVERY_UNLOADED_H */
