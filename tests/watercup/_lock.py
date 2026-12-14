#!/usr/bin/env python3
"""Single-writer guard for the measurement pipeline.

The mutation probe rewrites a port source in place and rebuilds that area's harness. If a parallel bake is running at
the same time, the baker compiles the MUTATED file and the resulting "divergence" is an artefact of the tool, not a
property of the port -- measured exactly once here: delegation_pins reported 1 mismatch, then graded 0/22 on the same
fixture, with 6/6 identical harness runs.

So: the pipeline has one writer at a time. Both tools take this lock; a stale lock (dead pid or older than 6h) is
reclaimed rather than blocking the next run forever.
"""
from __future__ import annotations

import os
import sys
import time

REPO = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
LOCK = os.path.join(REPO, ".testbin", "pipeline.lock")
STALE_SECS = 6 * 3600


def acquire(holder: str) -> bool:
    os.makedirs(os.path.dirname(LOCK), exist_ok=True)
    try:
        fd = os.open(LOCK, os.O_CREAT | os.O_EXCL | os.O_WRONLY)
    except FileExistsError:
        try:
            age = time.time() - os.path.getmtime(LOCK)
            pid = int((open(LOCK, encoding="utf-8", errors="replace").read().split()[0]) or 0)
        except (OSError, ValueError, IndexError):
            age, pid = 0, 0
        alive = False
        if pid:
            try:
                os.kill(pid, 0)
                alive = True
            except OSError:
                alive = False
        if alive and age < STALE_SECS:
            print(f"another measurement holds {LOCK} (pid {pid}, {age:.0f}s old); refusing to run concurrently")
            return False
        print(f"reclaiming stale lock (pid {pid}, {age:.0f}s old)")
        release()
        return acquire(holder)
    with os.fdopen(fd, "w", encoding="utf-8") as fh:
        fh.write(f"{os.getpid()} {holder}\n")
    return True


def release() -> None:
    try:
        os.remove(LOCK)
    except OSError:
        pass
