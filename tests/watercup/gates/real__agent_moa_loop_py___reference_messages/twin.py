'''twin for batch119:_reference_messages.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/moa_loop.py'
    PY_FN = '_reference_messages'
    C_FN = 'cc119_reference_messages_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy
        import json as _j
        _of = mod.flatten_message_text
        mod.flatten_message_text = lambda c: (fx.get('flat') or {}).get(_j.dumps(c, sort_keys=True, ensure_ascii=False), '')
        try:
            return _j.dumps(mod._reference_messages(_copy.deepcopy(fx.get('messages') or [])), sort_keys=True)
        finally:
            mod.flatten_message_text = _of

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
