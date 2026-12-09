"""twin for agent/bounded_response.py:read_streaming_error_body
(fake response; timeout arm unmeasured)."""
from watercup_twin_runtime import TwinBase


class _FakeResp:
    def __init__(self, chunks, raise_at):
        self._chunks = chunks
        self._raise_at = raise_at

    def iter_bytes(self):
        for i, c in enumerate(self._chunks):
            if self._raise_at is not None and i == self._raise_at:
                raise RuntimeError("transport boom")
            yield c

    def close(self):
        pass


class _Twin(TwinBase):
    PY_MODULE = "agent/bounded_response.py"
    PY_FN = "read_streaming_error_body"
    C_FN = "bounded_error_body_join"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("agent.bounded_response")
        chunks = [bytes.fromhex(h) for h in fx.get("chunks_hex") or []]
        resp = _FakeResp(chunks, fx.get("raise_at"))
        kw = {}
        if fx.get("max_bytes") is not None:
            kw["max_bytes"] = fx["max_bytes"]
        return mod.read_streaming_error_body(resp, **kw)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
