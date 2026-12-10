'''twin for batch104:_messages_match_scoped_identity.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/conversation_compression.py'
    PY_FN = '_messages_match_scoped_identity'
    C_FN = 'cc104_match_scoped_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        import copy as _copy
        return str(self._mod._messages_match_scoped_identity(_copy.deepcopy(fx.get('left')), _copy.deepcopy(fx.get('right'))))

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
