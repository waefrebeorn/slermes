"""twin for agent/model_metadata.py:_estimate_message_tokens_without_images.

The fixture is the message JSON, parsed on both sides. The function returns an int, so both sides cup its
decimal string (C `snprintf("%d")`, twin `str(int(result))`) -- a VALUE cup, not the C exit status.
"""
import json
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/model_metadata.py"
    PY_FN = "_estimate_message_tokens_without_images"
    C_FN = "agent_model_metadata_u_estimate_message_tokens_without_images"

    def call(self, inp, args, idx):
        return self._fn(json.loads(inp))

    def norm(self, c, result):
        c.valstr(str(int(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
