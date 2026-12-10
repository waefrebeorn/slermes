'''twin for gateway/status_phrases.py:_merge_phrase_mapping.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'gateway/status_phrases.py'
    PY_FN = '_merge_phrase_mapping'
    C_FN = 'sp78_merge_phrase_mapping_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy
        _cat = _copy.deepcopy(fx.get('catalog') or {})
        mod._merge_phrase_mapping(_cat, _copy.deepcopy(fx.get('section') or {}), inherited_mode=fx.get('inherited_mode'))
        import json as _j2
        return _j2.dumps(_cat, sort_keys=True)

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
