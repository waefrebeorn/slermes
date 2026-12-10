'''twin for batch171:get_disabled_skill_names.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/skill_utils.py'
    PY_FN = 'get_disabled_skill_names'
    C_FN = 'cc171_disabled_names_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy
        import json as _j
        import os as _os
        import gateway.session_context as _sc
        _o1 = mod._skills_cfg
        _o2 = mod.ESSENTIAL_SKILLS
        _o3 = _sc.get_session_env
        _prev_env = _os.environ.get('HERMES_PLATFORM')
        if fx.get('env_platform') is None:
            _os.environ.pop('HERMES_PLATFORM', None)
        else:
            _os.environ['HERMES_PLATFORM'] = str(fx.get('env_platform'))
        mod._skills_cfg = lambda: _copy.deepcopy(fx.get('cfg'))
        mod.ESSENTIAL_SKILLS = set(fx.get('essential') or [])
        _sc.get_session_env = lambda name: fx.get('session_env')
        try:
            _r = mod.get_disabled_skill_names(fx.get('platform'))
            return _j.dumps(sorted(_r), sort_keys=True)
        finally:
            mod._skills_cfg = _o1
            mod.ESSENTIAL_SKILLS = _o2
            _sc.get_session_env = _o3
            if _prev_env is None:
                _os.environ.pop('HERMES_PLATFORM', None)
            else:
                _os.environ['HERMES_PLATFORM'] = _prev_env

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
