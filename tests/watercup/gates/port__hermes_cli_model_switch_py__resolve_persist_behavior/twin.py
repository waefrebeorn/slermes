'''twin for hermes_cli/model_switch.py:resolve_persist_behavior.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/model_switch.py"
    PY_FN = "resolve_persist_behavior"
    C_FN = "msw33_resolve_persist_behavior_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        import hermes_cli.config as _cfgmod
        mod = _sys.modules.get("hermes_cli.model_switch")
        _orig = getattr(_cfgmod, "load_config", None)
        if fx.get("raises"):
            def _boom():
                raise RuntimeError("cfg boom")
            _cfgmod.load_config = _boom
        else:
            _cfgmod.load_config = lambda: fx.get("config")
        try:
            return "true" if mod.resolve_persist_behavior(bool(fx.get("is_global")), bool(fx.get("is_session")), bool(fx.get("is_once")), fx.get("explicit_provider") or "") else "false"
        finally:
            if _orig is not None:
                _cfgmod.load_config = _orig

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
