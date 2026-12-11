'''twin for batch423:message_len_fn.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'gateway/relay/adapter.py'
    PY_FN = 'message_len_fn'
    C_FN = 'cc423_message_len_fn_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import types as _types
        _Sub = type('_Sub', (mod.RelayAdapter,), {'connect': lambda self: None, 'disconnect': lambda self: None, 'get_chat_info': lambda self, cid: {}, 'send': lambda self, *a, **kw: None})
        _self = _Sub.__new__(_Sub)
        _self.descriptor = _types.SimpleNamespace(len_unit=fx.get('len_unit') or '')
        _o1 = getattr(mod, '_LEN_FNS', None)
        if _o1 is not None:
            def _fake_len_fn(s):
                return len(s)
            _fake_len_fn.__name__ = fx.get('mapped_fn') or 'len'
            mod._LEN_FNS = {(fx.get('len_unit') or ''): _fake_len_fn}
        try:
            return _self.message_len_fn.__name__
        finally:
            if _o1 is not None:
                mod._LEN_FNS = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
