'''twin for batch175:_is_cancellation.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/relay_llm.py'
    PY_FN = '_is_cancellation'
    C_FN = 'cc175_is_cancellation_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import asyncio as _asyncio
        _kinds = {'cancelled': _asyncio.CancelledError, 'interrupted': InterruptedError, 'keyboard': KeyboardInterrupt}
        _exc = _kinds.get(fx.get('kind'), ValueError)('x')
        return str(mod._is_cancellation(_exc))

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
