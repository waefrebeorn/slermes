'''twin for hermes_cli/skills_hub.py:_display_source.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/skills_hub.py"
    PY_FN = "_display_source"
    C_FN = "sh_display_source_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.skills_hub")
        import types as _types
        _r = _types.SimpleNamespace(source=fx.get("source") or "", extra=fx.get("extra"))
        return mod._display_source(_r)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
