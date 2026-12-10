'''twin for tools/discord_tool.py:_enrich_403.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "tools/discord_tool.py"
    PY_FN = "_enrich_403"
    C_FN = "disc42_enrich_403_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("tools.discord_tool")
        _orig = getattr(mod, "_ACTION_403_HINT", None)
        if _orig is not None:
            mod._ACTION_403_HINT = fx.get("hints") or {}
        try:
            return mod._enrich_403(fx.get("action") or "", fx.get("body") or "")
        finally:
            if _orig is not None: mod._ACTION_403_HINT = _orig

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
