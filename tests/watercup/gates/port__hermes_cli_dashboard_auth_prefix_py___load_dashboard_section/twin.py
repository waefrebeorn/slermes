'''twin for hermes_cli/dashboard_auth/prefix.py:_load_dashboard_section.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/dashboard_auth/prefix.py"
    PY_FN = "_load_dashboard_section"
    C_FN = "px26_load_section_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        import hermes_cli.config as _cfgmod
        mod = _sys.modules.get("hermes_cli.dashboard_auth.prefix")
        _orig = getattr(_cfgmod, "load_config", None)
        if fx.get("raises"):
            def _boom():
                raise RuntimeError("cfg boom")
            _cfgmod.load_config = _boom
        else:
            _cfgmod.load_config = lambda: fx.get("config")
        try:
            return _json.dumps(mod._load_dashboard_section())
        finally:
            if _orig is not None:
                _cfgmod.load_config = _orig

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
