'''twin for cli.py:_status_bar_visible_from_display_config.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/cli_terminal_input.py"
    PY_FN = "_status_bar_visible_from_display_config"
    C_FN = "cli_status_bar_visible_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = self._mod
        return "true" if mod._status_bar_visible_from_display_config(fx.get("display_config")) else "false"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
