"""twin for gateway/status.py:record_start_and_check_storm."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "gateway/status.py"
    PY_FN = "record_start_and_check_storm"
    C_FN = "record_start_and_check_storm"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import tempfile
        from datetime import datetime as _dt, timezone as _tz
        td = Path(tempfile.mkdtemp())
        ledger = td / "gateway-starts.log"
        ledger.parent.mkdir(parents=True, exist_ok=True)
        ledger.write_text("".join("%s\n" % e for e in (fx.get("entries") or [])))
        saved_home = mod.get_hermes_home
        saved_dt = mod.datetime
        class _FakeDt(_dt):
            @classmethod
            def now(cls, tz=None):
                return _dt.fromtimestamp(float(fx.get("now")), tz=_tz.utc)
        try:
            mod.get_hermes_home = lambda: td
            mod.datetime = _FakeDt
            r = self._fn(max_starts=int(fx.get("max_starts") or 5), window_s=float(fx.get("window_s") or 120.0))
            if r is None:
                lines = [l for l in ledger.read_text().splitlines() if l.strip()]
                _now = float(fx.get("now") or 0)
                _win = float(fx.get("window_s") or 120.0)
                _recent = sum(1 for l in lines if _now - _win < float(l) <= _now)
                return "0|%d" % _recent
            return "1|%s" % r.count
        finally:
            mod.get_hermes_home = saved_home
            mod.datetime = saved_dt

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
