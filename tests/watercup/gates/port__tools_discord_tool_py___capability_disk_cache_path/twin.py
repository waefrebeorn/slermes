'''twin for tools/discord_tool.py:_capability_disk_cache_path.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "tools/discord_tool.py"
    PY_FN = "_capability_disk_cache_path"
    C_FN = "disc42_capability_disk_cache_path_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        from pathlib import Path as _P
        import hermes_constants as _hc
        mod = _sys.modules.get("tools.discord_tool")
        _orig = getattr(_hc, "get_hermes_home", None)
        if _orig is not None:
            _hc.get_hermes_home = lambda: _P(fx.get("home") or "")
        try:
            return str(mod._capability_disk_cache_path())
        finally:
            if _orig is not None: _hc.get_hermes_home = _orig

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
