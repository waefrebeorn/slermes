"""twin for tools/microsoft_graph_client.py:post_json (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "plugins/teams_pipeline/graph_client.py"
    PY_FN = "post_json"
    C_FN = "tools_microsoft_graph_client_post_json"

    def norm(self, c, result):
        c.valstr(str(int(result)) if isinstance(result, (int, bool)) and not isinstance(result, str) else ("0" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
