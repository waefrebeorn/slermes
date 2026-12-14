"""twin for hermes_cli/model_setup_flows.py:_model_flow_azure_foundry (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/model_setup_flows_azure.py"
    PY_FN = "_model_flow_azure_foundry"
    C_FN = "msf_u_model_flow_azure_foundry"

    def norm(self, c, result):
        c.valstr(str(int(result)) if isinstance(result, (int, bool)) and not isinstance(result, str) else ("0" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
