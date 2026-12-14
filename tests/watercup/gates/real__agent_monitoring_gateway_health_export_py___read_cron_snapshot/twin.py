"""twin for agent/monitoring/gateway_health_export.py::_read_cron_snapshot.

Folds the SORTED METRIC NAMES, not the values: heartbeat_age_seconds / last_success_age_seconds are live floats
that move between reads, so a value cup can never match, while the set of names is stable and is exactly what
the C port is missing today.
"""
import dataclasses as _dc

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/monitoring/gateway_health_export.py"
    PY_FN = "_read_cron_snapshot"
    C_FN = "he_read_cron_snapshot"

    def call(self, inp, inputs, idx=0):
        snap = self._fn()
        if isinstance(snap, dict):
            metrics = snap.get("metrics") or []
        else:
            metrics = getattr(snap, "metrics", []) or []
        names = []
        for m in metrics:
            nm = m.get("name") if isinstance(m, dict) else getattr(m, "name", None)
            if nm:
                names.append(str(nm))
        return ",".join(sorted(names))

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else "")


_t = _Twin()
trace = _t.trace
run = _t.run
