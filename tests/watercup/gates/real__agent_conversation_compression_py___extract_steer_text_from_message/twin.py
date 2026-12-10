'''twin for batch102:_extract_steer_text_from_message.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/conversation_compression.py'
    PY_FN = '_extract_steer_text_from_message'
    C_FN = 'cc102_extract_steer_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        import copy as _copy
        _r = self._mod._extract_steer_text_from_message(_copy.deepcopy(fx.get('message')))
        return _r if isinstance(_r, str) else str(_r)

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
