"""twin for agent/transports/codex_event_projector.py:_project_dynamic_tool_call -- rewired 2026-12-13; the harness was a gap sentinel."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/transports/codex_event_projector.py"
    PY_FN = "_project_dynamic_tool_call"
    C_FN = "cep_project_dynamic_tool_call"

    def norm(self, c, result):
        c.valstr("" if result is None else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
