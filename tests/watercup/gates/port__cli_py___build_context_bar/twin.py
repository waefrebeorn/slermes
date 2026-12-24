"""twin for hermes_cli/cli_status_bar_mixin.py:_build_context_bar.
Fixture {"fx_hex": hex(json({"percent_used":P,"width":W}))}; returns the bar string."""
import json as _j
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/cli_status_bar_mixin.py"
    PY_FN = "_build_context_bar"
    C_FN = "cc1419_build_context_bar_json"

    def call(self, inp, inputs, idx=0):
        fx = _j.loads(bytes.fromhex(_j.loads(inp)["fx_hex"]).decode("utf-8"))
        return self._fn(fx.get("percent_used"), fx.get("width", 10))

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
