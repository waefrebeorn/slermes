"""twin for agent/tts_provider.py:resolve_output_format -- rewired 2026-12-13; the harness was a gap sentinel."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/tts_provider.py"
    PY_FN = "resolve_output_format"
    C_FN = "ttp_resolve_output_format"

    def norm(self, c, result):
        c.valstr("" if result is None else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
