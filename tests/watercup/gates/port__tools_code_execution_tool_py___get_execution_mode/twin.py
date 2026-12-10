'''twin for tools/code_execution_tool.py:_get_execution_mode.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "tools/code_execution_tool.py"
    PY_FN = "_get_execution_mode"
    C_FN = "cet41_get_execution_mode_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("tools.code_execution_tool")
        _o1 = getattr(mod, "_load_config", None)
        _o2 = getattr(mod, "EXECUTION_MODES", None)
        _o3 = getattr(mod, "DEFAULT_EXECUTION_MODE", None)
        if _o1 is not None: mod._load_config = lambda: {"mode": fx.get("config_mode")} if fx.get("config_mode") is not None else {}
        if _o2 is not None: mod.EXECUTION_MODES = frozenset(fx.get("modes") or [])
        if _o3 is not None: mod.DEFAULT_EXECUTION_MODE = fx.get("default") or ""
        try:
            return mod._get_execution_mode()
        finally:
            if _o1 is not None: mod._load_config = _o1
            if _o2 is not None: mod.EXECUTION_MODES = _o2
            if _o3 is not None: mod.DEFAULT_EXECUTION_MODE = _o3

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
