'''twin for batch238:_notify_fatal_error.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'gateway/platforms/base.py'
    PY_FN = '_notify_fatal_error'
    C_FN = 'cc238_notify_fatal_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        _Sub = type('Sub', (mod.BasePlatformAdapter,), {
            'connect': lambda self: None,
            'disconnect': lambda self: None,
            'get_chat_info': lambda self, *a, **k: None,
            'send': lambda self, *a, **k: None,
        })
        _obj = _Sub.__new__(_Sub)
        import json as _j, asyncio as _asyncio
        _calls = []
        async def _ahandler(adapter):
            _calls.append(['called'])
            if fx.get('handler_raises'):
                raise RuntimeError('boom')
        def _phandler(adapter):
            _calls.append(['called'])
            if fx.get('handler_raises'):
                raise RuntimeError('boom')
            return None
        if not fx.get('has_handler'):
            _obj._fatal_error_handler = None
        elif (fx.get('handler_kind') or 'coro') == 'coro':
            _obj._fatal_error_handler = _ahandler
        else:
            _obj._fatal_error_handler = _phandler
        try:
            _asyncio.run(_obj._notify_fatal_error())
            return f"{_j.dumps(_calls)}|{bool(_calls)}"
        except RuntimeError:
            return f"ERROR:RuntimeError|{bool(_calls)}"

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
