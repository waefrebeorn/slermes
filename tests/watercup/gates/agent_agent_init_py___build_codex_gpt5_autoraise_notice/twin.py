"""twin for agent/agent_init_compression_notice.py:_build_codex_gpt5_autoraise_notice.

Fixture: {"autoraise": {"model": ..., "from": ..., "to": ...}, "context_length": <int|absent>}.
Both sides emit the returned banner text exactly.
"""
import json

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/agent_init_compression_notice.py"
    PY_FN = "_build_codex_gpt5_autoraise_notice"
    NORM_NONE = True

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        ar = fx.get("autoraise") or {}
        ctx = fx.get("context_length")
        if ctx is not None:
            return self._fn(ar, ctx)
        return self._fn(ar)

    def norm(self, c, result):
        c.valstr("<NULL>" if result is None else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
