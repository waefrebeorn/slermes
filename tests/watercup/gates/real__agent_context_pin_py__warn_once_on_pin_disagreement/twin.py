"""twin for agent/context_pin.py:warn_once_on_pin_disagreement.

The advertised window is supplied through the REAL disk cache (written where the reference reads it),
so the "advertises" answer comes from the reference's own source chain -- and `_warned_pins` is the
reference's own module set, so the ONCE is the reference's dedupe, not a copy of it.
"""
import json
import os
import shutil
import tempfile

import agent.context_pin as cp

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/context_pin.py"
    PY_FN = "warn_once_on_pin_disagreement"
    C_FN = "w6_contextpin_633375_warn_once_on_pin_disagreement"

    def call(self, inp, inputs, idx=0):
        spec = json.loads(inp)
        import agent.model_metadata as mm
        home = tempfile.mkdtemp(prefix="wc_wop_py_")
        old = os.environ.get("HERMES_HOME")
        os.environ["HERMES_HOME"] = home
        try:
            disk = spec.get("disk")
            if disk:
                path = mm._get_model_metadata_cache_path()
                os.makedirs(os.path.dirname(str(path)), exist_ok=True)
                with open(path, "w", encoding="utf-8") as f:
                    json.dump(disk, f)
            cp._warned_pins.clear()
            seq = ""
            for c in spec.get("calls") or []:
                pin = c.get("pin", 0)
                kind = c.get("pin_kind", "int")
                if kind == "bool":
                    pin = bool(pin)
                elif kind == "float":
                    pin = float(pin)
                elif kind == "str":
                    pin = str(pin)
                elif kind == "none":
                    pin = None
                fired = cp.warn_once_on_pin_disagreement(c.get("model", ""), c.get("base_url", ""), pin)
                seq += "1" if fired else "0"
            return f"{seq};n={len(cp._warned_pins)}"
        finally:
            cp._warned_pins.clear()
            if old is None:
                os.environ.pop("HERMES_HOME", None)
            else:
                os.environ["HERMES_HOME"] = old
            shutil.rmtree(home, ignore_errors=True)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
