"""twin for agent/stream_single_writer.py:claim_stream_writer."""
from watercup_twin_runtime import TwinBase


class _FakeAgent:
    def __init__(self, fx):
        self._fx = fx

    def _claim_stream_writer(self):
        if self._fx.get("fence_raises"):
            raise RuntimeError("boom")
        return self._fx.get("fence_result")


class _Twin(TwinBase):
    PY_MODULE = "agent/stream_single_writer.py"
    PY_FN = "claim_stream_writer"
    C_FN = "ssw_claim_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("agent.stream_single_writer")
        agent = _FakeAgent(fx) if fx.get("has_fence") else object()
        return str(mod.claim_stream_writer(agent))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
