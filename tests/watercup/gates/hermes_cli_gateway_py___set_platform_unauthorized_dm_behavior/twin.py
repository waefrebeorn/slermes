"""twin for hermes_cli/gateway.py:_set_platform_unauthorized_dm_behavior (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/gateway_setup_wizard.py"
    PY_FN = "_set_platform_unauthorized_dm_behavior"
    C_FN = "cgw_u_set_platform_unauthorized_dm_behavior"

    def norm(self, c, result):
        c.valstr(str(int(result)) if isinstance(result, (int, bool)) and not isinstance(result, str) else ("0" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
