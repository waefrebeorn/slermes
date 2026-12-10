'''twin for batch239:_schedule_ephemeral_delete.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'gateway/platforms/base.py'
    PY_FN = '_schedule_ephemeral_delete'
    C_FN = 'cc239_schedule_delete_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import json as _j, types as _types, asyncio as _asyncio
        _calls = []
        async def _del(self, chat_id=None, message_id=None):
            _calls.append([chat_id, message_id])
            if fx.get('delete_raises'):
                raise RuntimeError('boom')
        _Sub = type('Sub', (mod.BasePlatformAdapter,), {
            'connect': lambda self: None,
            'disconnect': lambda self: None,
            'get_chat_info': lambda self, *a, **k: None,
            'send': lambda self, *a, **k: None,
            'delete_message': _del,
        })
        _obj = _Sub.__new__(_Sub)
        try:
            _obj.platform = mod.Platform((fx.get('platform_value') or 'telegram').lower())
        except Exception:
            _obj.platform = _types.SimpleNamespace(value=(fx.get('platform_value') or 'telegram').lower())
        _logs = []
        class _L:
            def debug(self, fmt, *a):
                _logs.append([fmt, *[str(x) for x in a]])
            def __getattr__(self, name):
                return lambda *a, **k: None
        _o2 = getattr(mod, 'logger', None)
        mod.logger = _L()
        async def _main():
            _obj._schedule_ephemeral_delete(fx.get('chat_id') or '', fx.get('message_id') or '', fx.get('ttl'))
            await _asyncio.sleep(1.6)
        try:
            _asyncio.run(_main())
            return f"{_j.dumps(_calls, sort_keys=True)}|{_j.dumps(_logs, sort_keys=True)}"
        finally:
            if _o2 is not None:
                mod.logger = _o2

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
