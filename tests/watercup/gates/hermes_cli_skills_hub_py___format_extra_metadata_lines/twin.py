'''twin for hermes_cli/skills_hub.py:_format_extra_metadata_lines.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/skills_hub.py"
    PY_FN = "_format_extra_metadata_lines"
    C_FN = "sh_format_extra_meta_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.skills_hub")
        return chr(10).join(mod._format_extra_metadata_lines(fx.get("extra") or {}))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
