"""twin for agent/transcription_provider.py:list_models -- rewired 2026-12-13; the harness was a gap sentinel."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/transcription_provider.py"
    PY_FN = "list_models"
    C_FN = "cli_agent_transcription_provider_list_models"

    def norm(self, c, result):
        c.valstr("" if result is None else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
