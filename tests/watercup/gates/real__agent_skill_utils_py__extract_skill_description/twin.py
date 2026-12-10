'''twin for batch168:extract_skill_description.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/skill_utils.py'
    PY_FN = 'extract_skill_description'
    C_FN = 'cc168_extract_description_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        _o1 = mod._normalize_skill_description
        _o2 = mod.clip_skill_description
        mod._normalize_skill_description = lambda fm: fx.get('normalized') or ''
        mod.clip_skill_description = lambda text, limit=None: fx.get('clipped')
        try:
            return str(mod.extract_skill_description({}, fx.get('limit')))
        finally:
            mod._normalize_skill_description = _o1
            mod.clip_skill_description = _o2

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
