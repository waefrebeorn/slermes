"""twin for tools/transcription_tools.py:_quote_command_stt_placeholder -- rewired 2026-12-13; the harness was a gap sentinel."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "tools/transcription_tools.py"
    PY_FN = "_quote_command_stt_placeholder"
    C_FN = "transcribe_quote_command_placeholder"

    def norm(self, c, result):
        c.valstr("" if result is None else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
