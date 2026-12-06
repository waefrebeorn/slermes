"""twin for cron/jobs.py:_record_load_stamp (core form).

Fixtures "DEPTH|STAMP_JSON"; packs the lock-state dict after the call.
"""
import json

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "cron/jobs.py"
    PY_FN = "_record_load_stamp"
    C_FN = "cronjobs_record_load_stamp_core"

    def call(self, inp, inputs, idx=0):
        depth_s, stamp_s = inp.split("|", 1)
        state = self._mod._jobs_lock_state
        saved_depth = getattr(state, "depth", 0)
        saved_stamp = getattr(state, "load_stamp", None)
        state.depth = int(depth_s)
        state.load_stamp = "ORIGINAL"
        try:
            self._fn(json.loads(stamp_s))
        finally:
            out = {"depth": state.depth, "load_stamp": getattr(state, "load_stamp", None)}
            state.depth = saved_depth
            state.load_stamp = saved_stamp
        return json.dumps(out)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
