"""twin for agent/secret_sources/base.py:is_valid_env_name."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/secret_sources/base.py"
    PY_FN = "is_valid_env_name"
    C_FN = "ssb_is_valid_env_name"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("agent.secret_sources.base") or _sys.modules.get("agent.secret_sources")
        f = getattr(mod, "is_valid_env_name", None)
        if f is None:
            import importlib
            f = importlib.import_module("agent.secret_sources.base").is_valid_env_name
        return "true" if f(fx.get("name")) else "false"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
