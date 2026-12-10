'''twin for batch168:skill_matches_environment.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/skill_utils.py'
    PY_FN = 'skill_matches_environment'
    C_FN = 'cc168_matches_environment_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy
        _o1 = mod._detect_environment
        mod._detect_environment = lambda tag: bool((fx.get('detect_map') or {}).get(tag, False))
        try:
            _fm = {'environments': _copy.deepcopy(fx.get('environments'))}
            return str(mod.skill_matches_environment(_fm))
        finally:
            mod._detect_environment = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
