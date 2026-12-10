'''twin for batch167:is_skill_description_truncated_for_prompt.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/skill_utils.py'
    PY_FN = 'is_skill_description_truncated_for_prompt'
    C_FN = 'cc167_desc_truncated_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        _o1 = mod._normalize_skill_description
        _o2 = mod.get_skill_desc_limit
        mod._normalize_skill_description = lambda fm: fx.get('normalized') or ''
        mod.get_skill_desc_limit = lambda: fx.get('limit_default') or 0
        try:
            return str(mod.is_skill_description_truncated_for_prompt({}, fx.get('limit')))
        finally:
            mod._normalize_skill_description = _o1
            mod.get_skill_desc_limit = _o2

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
