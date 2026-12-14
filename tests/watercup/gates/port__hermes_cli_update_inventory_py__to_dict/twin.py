"""twin for hermes_cli/update_inventory.py:to_dict (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase
import json as _j



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/update_inventory.py"
    PY_FN = "to_dict"
    C_FN = "upd_runtime_record_to_dict"

    # The port returns json_null(), so null is a VALUE: do not let TwinBase render None as "".
    NORM_NONE = True

    def norm(self, c, result):
        c.valstr(_j.dumps(result, sort_keys=True, separators=(",", ":")) if result is not None else "null")


_t = _Twin()
trace = _t.trace
run = _t.run
