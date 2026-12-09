'''twin for hermes_cli/goals.py:_goal_judge_max_tokens.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/goals.py"
    PY_FN = "_goal_judge_max_tokens"
    C_FN = "gl_judge_setting_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.goals")
        import importlib as _il
        cfgmod = _il.import_module("hermes_cli.config")
        orig = getattr(cfgmod, "load_config", None)
        def _load():
            if fx.get("present"):
                return {"auxiliary": {"goal_judge": {"max_tokens": fx.get("value")}}}
            return {}
        if orig is not None:
            cfgmod.load_config = _load
        try:
            return str(mod._goal_judge_max_tokens())
        finally:
            if orig is not None:
                cfgmod.load_config = orig

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
