'''twin for tools/file_operations.py:_expand_path.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "tools/file_operations.py"
    PY_FN = "_expand_path"
    C_FN = "fo43_expand_path_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        import types as _types
        import tools.terminal_tool_config as _ttc
        import tools.file_operations as _fo
        _cls = getattr(_fo, "ShellFileOperations", None) or getattr(_fo, "FileOperations", None)
        _orig_tr = getattr(_ttc, "translate_mounted_host_path", None)
        if _orig_tr is not None:
            _ttc.translate_mounted_host_path = lambda p, hr, cr: fx.get("translated")
        _obj = object.__new__(_cls) if _cls else _types.SimpleNamespace()
        _obj.env = _types.SimpleNamespace(host_cwd=fx.get("host_root"), host_cwd_mount=fx.get("mount"))
        def _fake_exec(cmd):
            if cmd == "echo $HOME":
                return _types.SimpleNamespace(exit_code=fx.get("home_rc") or 0, stdout=fx.get("home_out") or "")
            return _types.SimpleNamespace(exit_code=fx.get("user_rc") or 0, stdout=fx.get("user_out") or "")
        _obj._exec = _fake_exec
        try:
            return _obj._expand_path(fx.get("path") or "")
        finally:
            if _orig_tr is not None:
                _ttc.translate_mounted_host_path = _orig_tr

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
