'''twin for tools/environments/file_sync.py:_infer_host_path.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "tools/environments/file_sync.py"
    PY_FN = "_infer_host_path"
    C_FN = "fs42_infer_host_path_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        import types as _types
        import tools.environments.file_sync as _fs
        _obj = object.__new__(_fs.FileSyncManager)
        _orig = getattr(_fs, "_resolve_host_path_str", None)
        if _orig is not None:
            _fs._resolve_host_path_str = lambda p: (fx.get("resolved") or {}).get(p, p)
        try:
            _r = _obj._infer_host_path(fx.get("remote_path") or "", [tuple(p) for p in (fx.get("mapping") or [])], upload_only_host_paths=set(fx.get("upload_only") or []))
            return "null" if _r is None else str(_r)
        finally:
            if _orig is not None: _fs._resolve_host_path_str = _orig

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
