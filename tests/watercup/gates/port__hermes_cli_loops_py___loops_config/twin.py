'''twin for hermes_cli/loops.py:_loops_config.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/loops.py"
    PY_FN = "_loops_config"
    C_FN = "lp32_loops_config_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        import hermes_cli.config as _cfgmod
        mod = _sys.modules.get("hermes_cli.loops")
        _orig = getattr(_cfgmod, "load_config", None)
        if fx.get("raises"):
            def _boom():
                raise RuntimeError("cfg boom")
            _cfgmod.load_config = _boom
        else:
            _cfgmod.load_config = lambda: fx.get("config")
        try:
            return _json.dumps(mod._loops_config())
        finally:
            if _orig is not None:
                _cfgmod.load_config = _orig

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
