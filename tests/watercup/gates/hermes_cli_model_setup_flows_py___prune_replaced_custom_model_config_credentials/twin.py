"""twin for hermes_cli/model_setup_flows.py:_prune_replaced_custom_model_config_credentials (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/model_setup_flows_common.py"
    PY_FN = "_prune_replaced_custom_model_config_credentials"
    C_FN = "msf_u_prune_replaced_custom_model_config_credentials"

    def norm(self, c, result):
        c.valstr(str(int(result)) if isinstance(result, (int, bool)) and not isinstance(result, str) else ("0" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
