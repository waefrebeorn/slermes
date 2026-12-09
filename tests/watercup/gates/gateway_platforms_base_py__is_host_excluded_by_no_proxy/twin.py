"""twin for agent/proxy_bypass.py:should_bypass_proxy (env materialized)."""
import os as _os

from watercup_twin_runtime import TwinBase


def _env(fx):
    saved = {}
    for k in ("NO_PROXY", "no_proxy"):
        saved[k] = _os.environ.get(k)
        v = fx.get(k)
        if v is None:
            _os.environ.pop(k, None)
        else:
            _os.environ[k] = v
    return saved


def _restore(saved):
    for k, v in saved.items():
        if v is None:
            _os.environ.pop(k, None)
        else:
            _os.environ[k] = v


class _Twin(TwinBase):
    PY_MODULE = "gateway/platforms/base.py"
    PY_FN = "should_bypass_proxy"
    C_FN = "pb_should_bypass_proxy_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("agent.proxy_bypass")
        saved = _env(fx)
        try:
            if "hostname" in fx:
                gb = _sys.modules.get("gateway.platforms.base")
                return "true" if gb.is_host_excluded_by_no_proxy(fx.get("hostname"), fx.get("no_proxy")) else "false"
            targets = fx.get("targets")
            if isinstance(targets, list):
                targets = targets
            return "true" if mod.should_bypass_proxy(targets, no_proxy_value=fx.get("no_proxy")) else "false"
        finally:
            _restore(saved)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
