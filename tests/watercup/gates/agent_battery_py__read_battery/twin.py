"""twin for agent/battery.py:read_battery (psutil + time seams faked)."""
from watercup_twin_runtime import TwinBase


class _FakeTime:
    def __init__(self, values):
        self._it = iter(values)

    def monotonic(self):
        return next(self._it)

    def time(self):
        return 0.0


class _Twin(TwinBase):
    PY_MODULE = "agent/battery.py"
    PY_FN = "read_battery"
    C_FN = "battery_read_cached_raw"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        import types as _types
        fx = _json.loads(inp)
        mod = _sys.modules.get("agent.battery")
        calls = fx.get("calls") or []
        nows = [c.get("now") or 0.0 for c in calls]
        # one extra tick for the initial cache-miss read path parity
        fake_time = _FakeTime(nows + [nows[-1] if nows else 0.0])
        state = {"raw": None}

        class _Batt:
            def __init__(self, raw):
                self.percent = raw.get("percent") if raw else None
                self.power_plugged = raw.get("plugged") if raw else None

        fake_psutil = _types.SimpleNamespace(
            sensors_battery=lambda: (
                None if (state["raw"] or {}).get("state") != "ok"
                else _Batt(state["raw"])))
        old_time = mod.time
        old_psutil = _sys.modules.get("psutil")
        _sys.modules["psutil"] = fake_psutil
        mod.time = fake_time
        try:
            mod.clear_cache()
            out = None
            for c in calls:
                if c.get("clear"):
                    mod.clear_cache()
                state["raw"] = c.get("raw") or {}
                out = mod.read_battery(use_cache=bool(c.get("use_cache", True)))
        finally:
            mod.time = old_time
            if old_psutil is not None:
                _sys.modules["psutil"] = old_psutil
            else:
                _sys.modules.pop("psutil", None)
        return "%s|%s|%s" % (
            "true" if out.available else "false",
            out.percent if out.percent is not None else "null",
            ("true" if out.plugged else "false") if out.plugged is not None else "null")


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
