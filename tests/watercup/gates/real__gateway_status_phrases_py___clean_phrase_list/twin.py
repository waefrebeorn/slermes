'''twin for gateway/status_phrases.py:_clean_phrase_list.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'gateway/status_phrases.py'
    PY_FN = '_clean_phrase_list'
    C_FN = 'sp78_clean_phrase_list_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        import copy as _copy
        return self._mod._clean_phrase_list(_copy.deepcopy(fx.get('value')))

    def norm(self, c, result):
        import json as _j
        c.valstr(_j.dumps(result))


_t = _Twin()
trace = _t.trace
run = _t.run
