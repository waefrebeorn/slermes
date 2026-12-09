'''twin for hermes_cli/auth_minimax.py:_minimax_response_error_text (fake response).'''
from watercup_twin_runtime import TwinBase


class _FakeResp:
    def __init__(self, fx):
        self._fx = fx
        self.is_stream_consumed = bool(fx.get("consumed"))
        self.encoding = fx.get("encoding")
        self.closed = False

    @property
    def text(self):
        return self._fx.get("text") or ""

    def iter_bytes(self):
        for h in self._fx.get("chunks_hex") or []:
            yield bytes.fromhex(h)

    def close(self):
        self.closed = True


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/auth_minimax.py"
    PY_FN = "_minimax_response_error_text"
    C_FN = "auth_minimax_error_text_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.auth_minimax")
        kw = {}
        if fx.get("limit") is not None:
            kw["limit"] = fx["limit"]
        return mod._minimax_response_error_text(_FakeResp(fx), **kw)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
