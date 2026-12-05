"""twin for hermes_cli/update_cmd.py:_receipt_looks_unfinished (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/update_cmd_fleet.py"
    PY_FN = "_receipt_looks_unfinished"
    C_FN = "_receipt_looks_unfinished"

    def norm(self, c, result):
        c.valstr(str(int(result)) if isinstance(result, (int, bool)) and not isinstance(result, str) else ("0" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
