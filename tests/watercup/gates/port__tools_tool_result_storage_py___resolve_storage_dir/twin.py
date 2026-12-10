'''twin for tools/results.py:_resolve_storage_dir.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'tools/results.py'
    PY_FN = '_resolve_storage_dir'
    C_FN = 'trs45_resolve_storage_dir_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        import os as _os
        fx = _json.loads(inp)
        mod = _sys.modules.get('tools.results')
        import types as _types
        def _gt():
            if fx.get("raises"):
                raise RuntimeError("no temp")
            return fx.get("temp_dir")
        env = _types.SimpleNamespace(get_temp_dir=_gt if fx.get("has_getter") else None)
        mod.STORAGE_DIR = fx.get("storage_dir") or ""
        return mod._resolve_storage_dir(env)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
