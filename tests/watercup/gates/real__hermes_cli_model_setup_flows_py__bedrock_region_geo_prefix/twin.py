"""twin for hermes_cli/model_setup_flows.py:bedrock_region_geo_prefix (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/model_setup_flows_bedrock.py"
    PY_FN = "bedrock_region_geo_prefix"
    C_FN = "w19_modelsetup_405db7_region_geo_prefix"

    def norm(self, c, result):
        c.valstr(str(int(result)) if isinstance(result, (int, bool)) and not isinstance(result, str) else ("0" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
