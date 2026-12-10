'''twin for batch70:coerce_plaintext_gateway_command.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'gateway/platforms/base.py'
    PY_FN = 'coerce_plaintext_gateway_command'
    C_FN = 'gw70_coerce_plaintext_json'
    NORM_NONE = True

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        from types import SimpleNamespace as _NS
        _mt = getattr(mod.MessageType, fx.get('message_type') or 'TEXT')
        _ev = _NS(message_type=_mt, text=fx.get('text'), source=_NS(chat_type=fx.get('chat_type')))
        mod.coerce_plaintext_gateway_command(_ev)
        return _ev.text

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
