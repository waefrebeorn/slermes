'''twin for batch437:_with_format_hints_for_chat.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'gateway/relay/adapter.py'
    PY_FN = '_with_format_hints_for_chat'
    C_FN = 'cc437_with_hints_for_chat_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import json as _j
        _Sub = type('_Sub', (mod.RelayAdapter,), {'connect': lambda self: None, 'disconnect': lambda self: None, 'get_chat_info': lambda self, cid: {}, 'send': lambda self, *a, **kw: None})
        _self = _Sub.__new__(_Sub)
        _self._platform_by_chat = {'c1': fx.get('chat_platform')}
        _self.descriptor = fx.get('scalar')
        _o1 = getattr(mod.RelayAdapter, '_negotiated_descriptor', None)
        if _o1 is not None:
            mod.RelayAdapter._negotiated_descriptor = lambda self, p: fx.get('descriptor')
        _o2 = getattr(mod.RelayAdapter, '_chat_platform', None)
        if _o2 is not None:
            mod.RelayAdapter._chat_platform = lambda self, cid: fx.get('chat_platform')
        _o3 = getattr(mod.RelayAdapter, '_stamp_format_hints', None)
        if _o3 is not None:
            mod.RelayAdapter._stamp_format_hints = lambda self, d, p, m: fx.get('stamped')
        try:
            _r = _self._with_format_hints_for_chat('c1', {})
            return _j.dumps(_r, sort_keys=True) if _r is not None else 'None'
        finally:
            if _o1 is not None:
                mod.RelayAdapter._negotiated_descriptor = _o1
            if _o2 is not None:
                mod.RelayAdapter._chat_platform = _o2
            if _o3 is not None:
                mod.RelayAdapter._stamp_format_hints = _o3

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
