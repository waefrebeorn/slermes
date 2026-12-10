'''twin for batch175:_has_running_event_loop.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/relay_llm.py'
    PY_FN = '_has_running_event_loop'
    C_FN = 'cc175_has_running_loop_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import asyncio as _asyncio
        _o1 = _asyncio.get_running_loop
        def _get():
            if fx.get('has_loop'):
                return object()
            raise RuntimeError('no running loop')
        _asyncio.get_running_loop = _get
        try:
            return str(mod._has_running_event_loop())
        finally:
            _asyncio.get_running_loop = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
