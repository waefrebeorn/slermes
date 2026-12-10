'''twin for batch234:on_processing_complete.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'gateway/platforms/base.py'
    PY_FN = 'on_processing_complete'
    C_FN = 'cc234_processing_complete_json'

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
        import types as _types, asyncio as _asyncio, json as _j
        _calls = []
        async def _add(chat_id, message_id, emoji):
            _calls.append(['add', chat_id, message_id, emoji])
        async def _remove(chat_id, message_id):
            _calls.append(['remove', chat_id, message_id])
        _obj._OK_EMOJI = fx.get('ok_emoji')
        _obj._FAIL_EMOJI = fx.get('fail_emoji')
        if fx.get('has_add'):
            _obj._add_reaction = _add
        if fx.get('has_remove'):
            _obj._remove_reaction = _remove
        _ek = fx.get('enabled_kind') or 'missing'
        if _ek == 'callable':
            _obj._reactions_enabled = lambda: bool(fx.get('enabled_result'))
        elif _ek == 'value':
            _obj._reactions_enabled = True
        _ev = _types.SimpleNamespace(source=_types.SimpleNamespace(chat_id=fx.get('chat_id')),
                                     message_id=fx.get('message_id'))
        _outcome = getattr(mod.ProcessingOutcome, fx.get('outcome') or '', 'other')
        _asyncio.run(_obj.on_processing_complete(_ev, _outcome))
        return _j.dumps(_calls, sort_keys=True)

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
