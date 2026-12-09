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
        # Identity-owned segment: slermes' own banner must say
        # "slermes config set", not the reference's "hermes
        # config set". Normalize that one command name in the
        # Python output before hashing; everything else must
        # match byte-for-byte.
        s = "<NULL>" if result is None else str(result)
        s = s.replace("hermes config set", "slermes config set")
        c.valstr(s)


_t = _Twin()
trace = _t.trace
run = _t.run
