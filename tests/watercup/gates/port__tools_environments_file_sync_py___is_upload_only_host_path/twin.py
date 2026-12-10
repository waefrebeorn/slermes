'''twin for tools/environments/file_sync.py:_is_upload_only_host_path.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "tools/environments/file_sync.py"
    PY_FN = "_is_upload_only_host_path"
    C_FN = "fs42_is_upload_only_host_path_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        import tools.environments.file_sync as _fs
        _orig = getattr(_fs, "_resolve_host_path_str", None)
        if _orig is not None:
            _fs._resolve_host_path_str = lambda p: (fx.get("resolved") or {}).get(p, p)
        try:
            return "true" if _fs.FileSyncManager._is_upload_only_host_path(fx.get("host_path") or "", set(fx.get("set") or [])) else "false"
        finally:
            if _orig is not None: _fs._resolve_host_path_str = _orig

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
