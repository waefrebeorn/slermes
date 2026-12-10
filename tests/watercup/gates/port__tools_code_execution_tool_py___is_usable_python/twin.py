'''twin for tools/code_execution_tool.py:_is_usable_python.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "tools/code_execution_tool.py"
    PY_FN = "_is_usable_python"
    C_FN = "cee41_is_usable_python_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        import types as _types
        import tools.code_execution_env as _env
        _o1 = getattr(_env, "_usable_python_cache", None)
        _o2 = getattr(_env, "_probe_python", None)
        if _o1 is not None:
            _env._usable_python_cache = dict(fx.get("cache") or {})
        if _o2 is not None:
            _env._probe_python = lambda p, code: (_types.SimpleNamespace(returncode=fx.get("probe_rc")) if fx.get("probe_rc") is not None else None)
        try:
            return "true" if _env._is_usable_python(fx.get("python_path") or "") else "false"
        finally:
            if _o1 is not None: _env._usable_python_cache = _o1
            if _o2 is not None: _env._probe_python = _o2

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
