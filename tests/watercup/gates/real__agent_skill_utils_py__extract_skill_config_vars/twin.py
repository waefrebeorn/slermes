'''twin for batch168:extract_skill_config_vars.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/skill_utils.py'
    PY_FN = 'extract_skill_config_vars'
    C_FN = 'cc168_extract_config_vars_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy
        import json as _j
        _o1 = mod._hermes_metadata
        mod._hermes_metadata = lambda fm: _copy.deepcopy(fx.get('hermes') or {})
        try:
            _r = mod.extract_skill_config_vars({})
            return _j.dumps(_r, sort_keys=True)
        finally:
            mod._hermes_metadata = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
