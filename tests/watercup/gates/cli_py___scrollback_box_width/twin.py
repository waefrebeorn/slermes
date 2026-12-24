"""twin for hermes_cli/cli_status_bar_mixin.py:_scrollback_box_width — value comparison.

Fixture: {"fx_hex": hex(json({"width": N}))}. width is explicit (no terminal-env dependency)."""
import json as _j
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/cli_status_bar_mixin.py"
    PY_FN = "_scrollback_box_width"
    C_FN = "cc1419_scrollback_box_width_json"

    def call(self, inp, inputs, idx=0):
        raw = _j.loads(inp)
        fx = _j.loads(bytes.fromhex(raw["fx_hex"]).decode("utf-8"))
        r = self._fn(fx.get("width"))
        return str(int(r))

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
