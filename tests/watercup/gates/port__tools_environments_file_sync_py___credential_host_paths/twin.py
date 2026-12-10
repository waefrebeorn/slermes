'''twin for tools/environments/file_sync.py:_credential_host_paths.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "tools/environments/file_sync.py"
    PY_FN = "_credential_host_paths"
    C_FN = "fs42_credential_host_paths_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        import tools.credential_files as _cf
        import tools.environments.file_sync as _fs
        _orig = getattr(_cf, "get_credential_file_mounts", None)
        if _orig is not None:
            _cf.get_credential_file_mounts = lambda: fx.get("mounts") or []
        _orig2 = getattr(_fs, "_resolve_host_path_str", None)
        if _orig2 is not None:
            _fs._resolve_host_path_str = lambda p: (fx.get("resolved") or {}).get(p, p)
        try:
            return ",".join(sorted(_fs._credential_host_paths()))
        finally:
            if _orig is not None: _cf.get_credential_file_mounts = _orig
            if _orig2 is not None: _fs._resolve_host_path_str = _orig2

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
