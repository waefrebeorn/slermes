# slermes swarm workflow (canonical loop)

Why this exists: the last runs burned turns because agents wrote straight into the
main worktree, branches were merged without a diff check, and one corrupt worktree
(90k deletions) poisoned the tree. This page is the only way batches are run.

## Rules (non-negotiable)

1. One batch = one worktree + one branch, created from current `main`.
   `git worktree add .swarm/wt-<name> -b swarm/<name> main`
   Never edit a batch file in the main worktree. Main is integration-only.
2. The agent must show a real diff before `IMPLEMENTED` is written:
   `git diff --stat main...swarm/<name>` must show insertions in a `.c` file.
   No diff = no-op = drop the batch. `IMPLEMENTED` alone means nothing.
3. Verify before merge: every changed `.c` builds with
   `bash tools/fast.sh obj <file>` -> RC 0. Build failures block the merge.
4. Merge with `-X ours` so main wins conflicts (e.g. a file already patched by an
   earlier batch). Never a plain merge that can revert earlier work.
5. After merge, rebuild the merged files and report the real diff stat and build
   RC. Unlinked, duplicative, or unbuilded work is not "done".
6. Worktrees are disposable after a verified merge. Corrupt worktree (hundreds of
   thousands of deletions) is killed and recreated, never repaired.

## Batch loop (one command)

    bash tools/swarm/batch.sh new   <name>            # worktree + branch from main
    <agent edits the batch's .c files, commits them in the worktree>
    bash tools/swarm/batch.sh verify <name>            # diff must be real, builds RC 0
    bash tools/swarm/batch.sh merge  <name>            # -X ours, rebuild, report

If a batch is not implemented, say so with the diff stat and drop it. Do not
write `IMPLEMENTED` as a substitute for a diff.

## Gate note

`tools/fast.sh gate <gate-name>` runs one gate (harness rebuilt after the archive
change). Gate names look like `port__<module>_py__<func>` or `agent_<module>_py__<func>`.
A batch with no gate is built-and-diffed only; that is a lower tier, not parity.

## Current state (after 2026-12-23 cleanup)

- main: r6b (change_watcher +69), r8b (skills_sync +210/-18), r7b (tirith +117),
  r3-chat (chat_completion_helpers +436) merged; builds RC 0.
- Pending branches (not merged, duplicate review first): swarm/r4-sessions (+403),
  swarm/r5-providers (+111). Their worktrees are kept for that review.
- main WIP from an abandoned batch is stashed: `git stash list` ->
  `wip-20261223-main-WIP` (port_early_recovery, plugins, i18n churn, wc_run,
  tools/fast.sh). Not merged; needs its own batch/verification.
