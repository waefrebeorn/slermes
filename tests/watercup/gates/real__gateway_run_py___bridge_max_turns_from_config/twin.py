"""twin for gateway/run.py:_bridge_max_turns_from_config."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "gateway/run.py"
    PY_FN = "_bridge_max_turns_from_config"
    C_FN = "gw_bridge_env_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        import gateway.platforms._shared as _shared
        home = Path(tempfile.mkdtemp(prefix="wc_bridge_"))
        if fx.get("exists"):
            import json as _json
            cfg = {}
            if fx.get("agent") is not None:
                cfg["agent"] = fx.get("agent")
            if fx.get("sessions") is not None:
                cfg["sessions"] = fx.get("sessions")
            (home / "config.yaml").write_text(_json.dumps(cfg), encoding="utf-8")
        saved_scoped = _shared.profile_scoped
        saved_env = {k: os.environ.get(k) for k in ("HERMES_MAX_ITERATIONS", "HERMES_SEARCH_SLOW_MS")}
        try:
            _shared.profile_scoped = lambda: bool(fx.get("scoped"))
            for k in saved_env:
                os.environ.pop(k, None)
            self._fn(home)
            parts = []
            if "HERMES_MAX_ITERATIONS" in os.environ:
                parts.append("HERMES_MAX_ITERATIONS=" + os.environ["HERMES_MAX_ITERATIONS"])
            elif fx.get("agent") is not None and isinstance(fx.get("agent"), dict) and fx.get("agent").get("max_turns", "ABSENT") is None:
                parts.append("HERMES_MAX_ITERATIONS=<cleared>")
            if "HERMES_SEARCH_SLOW_MS" in os.environ:
                parts.append("HERMES_SEARCH_SLOW_MS=" + os.environ["HERMES_SEARCH_SLOW_MS"])
            return ";".join(parts)
        finally:
            _shared.profile_scoped = saved_scoped
            for k, v in saved_env.items():
                if v is None:
                    os.environ.pop(k, None)
                else:
                    os.environ[k] = v

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
