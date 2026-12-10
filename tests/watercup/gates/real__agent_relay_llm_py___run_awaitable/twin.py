'''twin for batch177:_run_awaitable.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/relay_llm.py'
    PY_FN = '_run_awaitable'
    C_FN = 'cc177_run_awaitable_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import inspect as _inspect
        import asyncio as _asyncio
        import copy as _copy
        import json as _j
        _o1 = _inspect.isawaitable
        _o2 = mod._has_running_event_loop
        _o3 = _asyncio.run
        _inspect.isawaitable = lambda v: bool(fx.get('is_awaitable'))
        mod._has_running_event_loop = lambda: bool(fx.get('has_loop'))
        _asyncio.run = lambda coro: _copy.deepcopy(fx.get('result'))
        try:
            _r = mod._run_awaitable(_copy.deepcopy(fx.get('value')))
            return _j.dumps(_r, sort_keys=True)
        finally:
            _inspect.isawaitable = _o1
            mod._has_running_event_loop = _o2
            _asyncio.run = _o3

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
