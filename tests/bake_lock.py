#!/usr/bin/env python3
"""bake_lock.py -- one baker at a time, because two bakers fight over .testbin.

`bake_all_oracles.py --only X` and `--only Y` are not independent: both call `make` for shared objects, both write
`.testbin/bake_all/_objcache/<area>.json`, and a build that loses the race leaves a half-written exe behind. The
symptom is indistinguishable from a dead area: "FATAL missing defs", "PYERR FileNotFoundError", `<no output>` -- none of
which reproduce a minute later, alone. Two bakers today produced eleven such phantoms in one sweep.

So: an advisory lock around a bake. It is fail-open on purpose -- if the holder dies, or the wait runs out, the bake
proceeds -- because a lock that can wedge the measurement tool is worse than the race it prevents.

    from bake_lock import bake_lock
    with bake_lock():
        ...build/run...
"""
from __future__ import annotations

import contextlib
import os
import time

LOCK = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), ".testbin", "bake.lock")


@contextlib.contextmanager
def bake_lock(wait_s: float = 600.0, stale_s: float = 900.0):
    os.makedirs(os.path.dirname(LOCK), exist_ok=True)
    held = False
    deadline = time.time() + wait_s
    while True:
        try:
            fd = os.open(LOCK, os.O_CREAT | os.O_EXCL | os.O_WRONLY)
            os.write(fd, str(os.getpid()).encode())
            os.close(fd)
            held = True
            break
        except FileExistsError:
            try:
                age = time.time() - os.path.getmtime(LOCK)
            except OSError:
                age = 0.0
            if age > stale_s:
                with contextlib.suppress(OSError):
                    os.unlink(LOCK)
                continue
            if time.time() > deadline:
                break                      # fail open: never wedge the measurement tool
            time.sleep(0.5)
        except OSError:
            break                          # no lockable dir: over a lock, never over a measurement
    try:
        yield held
    finally:
        if held:
            with contextlib.suppress(OSError):
                os.unlink(LOCK)
