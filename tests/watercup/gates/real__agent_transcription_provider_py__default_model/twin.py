"""twin for agent/transcription_provider.py:default_model -- rewired 2026-12-13; the harness was a gap sentinel."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/transcription_provider.py"
    PY_FN = "default_model"
    C_FN = "cli_agent_transcription_provider_default_model"

    def norm(self, c, result):
        c.valstr("" if result is None else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
