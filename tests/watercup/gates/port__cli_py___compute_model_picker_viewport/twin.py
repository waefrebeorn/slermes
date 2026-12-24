"""twin for hermes_cli/cli_model_switch_mixin.py:_compute_model_picker_viewport.
Pure geometry; fixture is {"fx_hex": hex(json(params))}; returns "offset,visible"."""
import json as _j
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/cli_model_switch_mixin.py"
    PY_FN = "_compute_model_picker_viewport"
    C_FN = "cc_model_picker_viewport_json"

    def call(self, inp, inputs, idx=0):
        fx = _j.loads(bytes.fromhex(_j.loads(inp)["fx_hex"]).decode("utf-8"))
        o, v = self._fn(**fx)
        return "%d,%d" % (int(o), int(v))

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
