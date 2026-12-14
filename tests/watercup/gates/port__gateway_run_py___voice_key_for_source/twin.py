"""twin for gateway/run_voice.py:_voice_key_for_source -- rewired 2026-12-13; the harness was a gap sentinel."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "gateway/run_voice.py"
    PY_FN = "_voice_key_for_source"
    C_FN = "voice_key_for_source"

    def norm(self, c, result):
        c.valstr("" if result is None else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
