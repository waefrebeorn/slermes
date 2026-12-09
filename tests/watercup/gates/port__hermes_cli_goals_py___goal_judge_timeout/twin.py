'''twin for hermes_cli/goals.py:_goal_judge_timeout.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/goals.py"
    PY_FN = "_goal_judge_timeout"
    C_FN = "gl26_goal_judge_timeout_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        import hermes_cli.config as _cfgmod
        mod = _sys.modules.get("hermes_cli.goals")
        _orig = getattr(_cfgmod, "load_config", None)
        if fx.get("raises"):
            def _boom():
                raise RuntimeError("cfg boom")
            _cfgmod.load_config = _boom
        else:
            _cfgmod.load_config = lambda: fx.get("config")
        try:
            return repr(mod._goal_judge_timeout())
        finally:
            if _orig is not None:
                _cfgmod.load_config = _orig

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
