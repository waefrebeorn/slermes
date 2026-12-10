'''twin for batch135:_derive_stream_stale_timeout.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/chat_completion_helpers.py'
    PY_FN = '_derive_stream_stale_timeout'
    C_FN = 'cc135_derive_stream_stale_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        _o1 = mod._cloud_stale_timeout_for
        mod._cloud_stale_timeout_for = lambda agent, kw: fx.get('cloud_result')
        try:
            return str(mod._derive_stream_stale_timeout(None, {}))
        finally:
            mod._cloud_stale_timeout_for = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
