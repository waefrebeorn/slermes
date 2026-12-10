'''twin for tools/file_operations.py:_escape_shell_arg.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "tools/file_operations.py"
    PY_FN = "_escape_shell_arg"
    C_FN = "fo43_escape_shell_arg_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        import types as _types
        import tools.environments.local as _local
        import tools.file_operations as _fo
        _cls = getattr(_fo, "ShellFileOperations", None) or getattr(_fo, "FileOperations", None)
        _orig_bsp = getattr(_local, "_bash_safe_path", None)
        _orig_win = getattr(_local, "_IS_WINDOWS", None)
        if _orig_bsp is not None:
            _local._bash_safe_path = lambda a: fx.get("translated") if fx.get("translated") is not None else a
        if _orig_win is not None:
            _local._IS_WINDOWS = bool(fx.get("is_windows"))
        _obj = object.__new__(_cls) if _cls else _types.SimpleNamespace()
        _obj.env = _types.SimpleNamespace(is_local=bool(fx.get("is_local")))
        try:
            return _obj._escape_shell_arg(fx.get("arg") or "", fx.get("translate") if isinstance(fx.get("translate"), bool) else True)
        finally:
            if _orig_bsp is not None: _local._bash_safe_path = _orig_bsp
            if _orig_win is not None: _local._IS_WINDOWS = _orig_win

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
