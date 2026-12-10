'''twin for batch169:resolve_skill_config_values.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/skill_utils.py'
    PY_FN = 'resolve_skill_config_values'
    C_FN = 'cc169_resolve_config_values_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy
        import json as _j
        _o1 = mod._load_raw_config
        _o2 = mod._expand_skill_config_path
        mod._load_raw_config = lambda: _copy.deepcopy(fx.get('config') or {})
        mod._expand_skill_config_path = lambda v: (fx.get('expanded_map') or {}).get(v, v)
        try:
            _r = mod.resolve_skill_config_values(_copy.deepcopy(fx.get('config_vars') or []))
            return _j.dumps(_r, sort_keys=True)
        finally:
            mod._load_raw_config = _o1
            mod._expand_skill_config_path = _o2

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
