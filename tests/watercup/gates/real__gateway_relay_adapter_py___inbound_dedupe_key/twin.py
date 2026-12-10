'''twin for batch261:RelayAdapter._inbound_dedupe_key.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'gateway/relay/adapter.py'
    PY_FN = 'RelayAdapter._inbound_dedupe_key'
    C_FN = 'cc261_dedupe_key_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import types as _types, copy as _copy
        _Sub = type('Sub', (mod.RelayAdapter,), {})
        _obj = _Sub.__new__(_Sub)
        _src = _types.SimpleNamespace(chat_id=fx.get('chat_id'), platform=fx.get('platform'))
        _ev = _types.SimpleNamespace(source=_src, message_id=fx.get('message_id'))
        _r = _obj._inbound_dedupe_key(_ev)
        return str(_r) if _r is not None else 'None'

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
