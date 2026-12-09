'''twin for hermes_cli/curator.py:_idle_days (now patched).'''
import datetime as _dt

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/curator.py"
    PY_FN = "_idle_days"
    C_FN = "cu_idle_days_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.curator")
        now = _dt.datetime.fromisoformat(fx.get("now_iso") or "2026-01-01T00:00:00+00:00")
        if now.tzinfo is None:
            now = now.replace(tzinfo=_dt.timezone.utc)
        orig_dt = getattr(mod, "datetime", None)
        class _FakeDT(_dt.datetime):
            @classmethod
            def now(cls, tz=None):
                return now.astimezone(tz) if tz is not None else now.replace(tzinfo=None)
        if orig_dt is not None:
            mod.datetime = _FakeDT
        try:
            r = mod._idle_days(fx.get("record") or {})
            return "null" if r is None else str(r)
        finally:
            if orig_dt is not None:
                mod.datetime = orig_dt

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
