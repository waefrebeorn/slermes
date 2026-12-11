'''twin for batch437:_descriptor_for_chat.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'gateway/relay/adapter.py'
    PY_FN = '_descriptor_for_chat'
    C_FN = 'cc437_descriptor_for_chat_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        _Sub = type('_Sub', (mod.RelayAdapter,), {'connect': lambda self: None, 'disconnect': lambda self: None, 'get_chat_info': lambda self, cid: {}, 'send': lambda self, *a, **kw: None})
        _self = _Sub.__new__(_Sub)
        _self._platform_by_chat = {'c1': fx.get('chat_platform')} if fx.get('chat_platform') else {}
        _self.descriptor = fx.get('scalar')
        _o1 = getattr(mod.RelayAdapter, '_negotiated_descriptor', None)
        if _o1 is not None:
            mod.RelayAdapter._negotiated_descriptor = lambda self, p: fx.get('negotiated')
        try:
            return str(_self._descriptor_for_chat('c1', fx.get('platform_arg')))
        finally:
            if _o1 is not None:
                mod.RelayAdapter._negotiated_descriptor = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
