'''twin for hermes_cli/linux_desktop_entry.py:render_desktop_entry.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/linux_desktop_entry.py"
    PY_FN = "render_desktop_entry"
    C_FN = "lde32_render_desktop_entry_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.linux_desktop_entry")
        return mod.render_desktop_entry(fx.get("exec_command") or "", fx.get("icon") or "")

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
