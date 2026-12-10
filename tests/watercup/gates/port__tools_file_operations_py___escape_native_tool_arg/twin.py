'''twin for tools/file_operations.py:_escape_native_tool_arg.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "tools/file_operations.py"
    PY_FN = "_escape_native_tool_arg"
    C_FN = "fo43_escape_native_tool_arg_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        import types as _types
        import tools.environments.local as _local
        import tools.file_operations as _fo
        _cls = getattr(_fo, "ShellFileOperations", None) or getattr(_fo, "FileOperations", None)
        _orig = getattr(_local, "_IS_WINDOWS", None)
        _orig2 = getattr(_local, "_msys_to_windows_path", None)
        if _orig is not None: _local._IS_WINDOWS = bool(fx.get("is_windows"))
        if _orig2 is not None: _local._msys_to_windows_path = lambda a: fx.get("converted") if fx.get("converted") is not None else a
        _obj = object.__new__(_cls) if _cls else _types.SimpleNamespace()
        try:
            return _obj._escape_native_tool_arg(fx.get("arg") or "")
        finally:
            if _orig is not None: _local._IS_WINDOWS = _orig
            if _orig2 is not None: _local._msys_to_windows_path = _orig2

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
