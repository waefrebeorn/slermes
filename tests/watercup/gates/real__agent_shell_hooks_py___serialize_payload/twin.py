'''twin for batch210:_serialize_payload.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/shell_hooks.py'
    PY_FN = '_serialize_payload'
    C_FN = 'cc210_serialize_payload_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy, json as _j
        _o1 = mod._payload_fields
        mod._payload_fields = lambda kwargs: _copy.deepcopy(fx.get('fields') or {})
        try:
            _s = mod._serialize_payload(fx.get('event') or '', {})
            return _j.dumps(_j.loads(_s), sort_keys=True)
        finally:
            mod._payload_fields = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
