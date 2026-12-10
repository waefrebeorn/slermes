'''twin for batch170:is_excluded_skill_path.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/skill_utils.py'
    PY_FN = 'is_excluded_skill_path'
    C_FN = 'cc170_excluded_path_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        _o1 = mod.EXCLUDED_SKILL_DIRS
        _o2 = mod.is_skill_support_path
        mod.EXCLUDED_SKILL_DIRS = set(fx.get('excluded') or [])
        mod.is_skill_support_path = lambda path, root=None: bool(fx.get('support'))
        try:
            return str(mod.is_excluded_skill_path(fx.get('path')))
        finally:
            mod.EXCLUDED_SKILL_DIRS = _o1
            mod.is_skill_support_path = _o2

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
