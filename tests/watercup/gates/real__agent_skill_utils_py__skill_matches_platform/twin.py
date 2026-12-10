'''twin for batch169:skill_matches_platform.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/skill_utils.py'
    PY_FN = 'skill_matches_platform'
    C_FN = 'cc169_matches_platform_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import sys as _sys
        import copy as _copy
        _o1 = _sys.platform
        _o2 = mod.PLATFORM_MAP
        _sys.platform = fx.get('sys_platform') or ''
        mod.PLATFORM_MAP = dict(fx.get('platform_map') or {})
        try:
            return str(mod.skill_matches_platform({'platforms': _copy.deepcopy(fx.get('platforms'))}))
        finally:
            _sys.platform = _o1
            mod.PLATFORM_MAP = _o2

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
