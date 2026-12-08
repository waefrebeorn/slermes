"""twin for cron/scheduler_provider.py:_start_multiplex."""
import io
import json
import logging
import os
import queue
import re
import sqlite3
import sys
import tempfile
import threading
import time
import types
from datetime import datetime, timedelta, timezone, UTC
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "cron/scheduler_provider.py"
    PY_FN = "_start_multiplex"
    C_FN = "_start_multiplex"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            import contextlib as _ctxmod
            mod = self._mod
            Base = vars(mod).get("CronScheduler")
            class _P(Base):
                @property
                def name(self):
                    return "probe"
                def start(self, stop_event, **kw):
                    return None
            obj = vars(mod).get("InProcessCronScheduler")()
            d = Path(tempfile.mkdtemp(prefix="ve-mux-"))
            home = d / "home1"
            home.mkdir(parents=True)
            saved = {k: sys.modules.get(k) for k in ("cron.scheduler", "cron.jobs", "cron.scheduler_ownership", "cron.dispatch_hold")}
            sched = types.ModuleType("cron.scheduler")
            class _Yielded(Exception):
                pass
            sched.CronTickYielded = _Yielded
            sched._is_fd_exhaustion = lambda e: False
            tick_seen = []
            stop_event = threading.Event()
            def _tick(verbose=False, adapters=None, loop=None, sync=False, can_dispatch=None):
                tick_seen.append(adapters)
                stop_event.set()
            sched.tick = _tick
            jobsmod = types.ModuleType("cron.jobs")
            beats = []
            jobsmod.record_ticker_heartbeat = lambda *a, **k: beats.append(("beat", a, k))
            jobsmod.record_ticker_error = lambda *a, **k: beats.append(("err", a, k))
            jobsmod.clear_ticker_error = lambda *a, **k: beats.append(("clear", a, k))
            ownmod = types.ModuleType("cron.scheduler_ownership")
            registered = []
            ownmod.register_ticked_homes = lambda homes: registered.append(list(homes))
            holdmod = types.ModuleType("cron.dispatch_hold")
            holdmod.note_dispatching = lambda: None
            holdmod.note_held_profiles = lambda homes: None
            orig_existing = mod._existing_profile_homes
            orig_scope = mod._profile_cron_scope
            try:
                sys.modules["cron.scheduler"] = sched
                sys.modules["cron.jobs"] = jobsmod
                sys.modules["cron.scheduler_ownership"] = ownmod
                sys.modules["cron.dispatch_hold"] = holdmod
                mod._existing_profile_homes = lambda homes: [("work", home)]
                mod._profile_cron_scope = lambda h: _ctxmod.nullcontext()
                obj.recover_interrupted = lambda: 0
                obj._start_multiplex(stop_event, profile_homes="x", interval=60)
                return "%d:%d:%d" % (len(tick_seen), len(registered), len(beats))
            finally:
                mod._existing_profile_homes = orig_existing
                mod._profile_cron_scope = orig_scope
                for _k, _v in saved.items():
                    if _v is None:
                        sys.modules.pop(_k, None)
                    else:
                        sys.modules[_k] = _v
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
