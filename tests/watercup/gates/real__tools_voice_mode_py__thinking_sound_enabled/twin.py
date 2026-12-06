"""twin for speech/voice/mode.py:thinking_sound_enabled.

LIVE reads _voice_config(); the C entry takes the config dict. The twin patches the module's reader with the
fixture so both sides decide from the same dict instead of from this machine's settings.
"""
import json

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "speech/voice/mode.py"
    PY_FN = "thinking_sound_enabled"

    def call(self, inp, inputs, idx=0):
        cfg = json.loads(inp)
        self._mod._voice_config = lambda: cfg
        return self._fn()

    def norm(self, c, result):
        c.valstr("1" if result else "0")


_t = _Twin()
trace = _t.trace
run = _t.run
