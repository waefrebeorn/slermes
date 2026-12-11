'''twin for batch423:supports_status_text.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'gateway/relay/adapter.py'
    PY_FN = 'supports_status_text'
    C_FN = 'cc423_supports_status_text_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import types as _types
        _Sub = type('_Sub', (mod.RelayAdapter,), {'connect': lambda self: None, 'disconnect': lambda self: None, 'get_chat_info': lambda self, cid: {}, 'send': lambda self, *a, **kw: None})
        _self = _Sub.__new__(_Sub)
        _plat = type('_P', (), {'value': 'slack'})() if fx.get('is_slack') else type('_P', (), {'value': 'telegram'})()
        _slack = getattr(mod, '_SLACK', None)
        if fx.get('is_slack') and _slack is not None:
            _plat = _slack
        _self.descriptor = _types.SimpleNamespace(platform=_plat)
        return str(_self.supports_status_text)

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
