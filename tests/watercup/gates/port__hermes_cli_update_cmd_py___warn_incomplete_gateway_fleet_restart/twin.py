"""twin for hermes_cli/update_cmd.py:_warn_incomplete_gateway_fleet_restart (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/update_cmd_fleet.py"
    PY_FN = "_warn_incomplete_gateway_fleet_restart"
    C_FN = "uc_warn_incomplete_gateway_fleet_restart"

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else ("" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
