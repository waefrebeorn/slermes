'''twin for hermes_cli/prompt_stash.py:build_preview.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/prompt_stash.py"
    PY_FN = "build_preview"
    C_FN = "pst36_build_preview_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.prompt_stash")
        return mod.build_preview(fx.get("text"), fx.get("width") or 0)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
