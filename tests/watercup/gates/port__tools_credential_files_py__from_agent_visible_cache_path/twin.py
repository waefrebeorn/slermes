'''twin for tools/credential_files.py:from_agent_visible_cache_path.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "tools/credential_files.py"
    PY_FN = "from_agent_visible_cache_path"
    C_FN = "cf41_from_agent_visible_cache_path_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("tools.credential_files")
        _o1 = getattr(mod, "_terminal_backend", None)
        _o2 = getattr(mod, "_remap_cache_path", None)
        if _o1 is not None: mod._terminal_backend = lambda: fx.get("backend") or ""
        if _o2 is not None: mod._remap_cache_path = lambda *a, **k: fx.get("mapped")
        try:
            return mod.from_agent_visible_cache_path(fx.get("container_path") or "")
        finally:
            if _o1 is not None: mod._terminal_backend = _o1
            if _o2 is not None: mod._remap_cache_path = _o2

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
