'''twin for batch266:RelayAdapter._send_lifecycle_ack.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'gateway/relay/adapter.py'
    PY_FN = 'RelayAdapter._send_lifecycle_ack'
    C_FN = 'cc266_lifecycle_ack_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import types as _types, copy as _copy
        _Sub = type('Sub', (mod.RelayAdapter,), {})
        _obj = _Sub.__new__(_Sub)
        _obj._platform_by_chat = dict(fx.get('platform_by_chat') or {})
        _obj.descriptor = _types.SimpleNamespace(platform=fx.get('descriptor_platform'))
        _obj.config = _types.SimpleNamespace(extra=_copy.deepcopy(fx.get('extra')))
        import asyncio as _asyncio, json as _j
        _calls = []
        async def _send(chat_id, text, metadata=None, **kw):
            _calls.append([chat_id, text, _copy.deepcopy(metadata)])
            if fx.get('send_raises'):
                raise RuntimeError('boom')
        _obj.send = _send
        _obj._lifecycle_ack_tasks = set()
        _logs = []
        class _L:
            def debug(self, fmt, *a, **k):
                _logs.append([fmt])
            def __getattr__(self, name):
                return lambda *a, **k: None
        _oL = getattr(mod, 'logger', None)
        mod.logger = _L()
        async def _main():
            _obj._send_lifecycle_ack(fx.get('chat_id') or '', fx.get('text') or '', _copy.deepcopy(fx.get('metadata') or {}))
            await _asyncio.sleep(0.3)
        try:
            _asyncio.run(_main())
            return f"{_j.dumps(_calls, sort_keys=True)}|{_j.dumps(_logs, sort_keys=True)}|{len(_obj._lifecycle_ack_tasks)}"
        finally:
            if _oL is not None:
                mod.logger = _oL

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
