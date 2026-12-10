'''twin for batch380:validate_profile_name.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/profiles.py'
    PY_FN = 'validate_profile_name'
    C_FN = 'cc380_validate_profile_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        _o1 = getattr(mod, '_suggest_profile_name', None)
        _o2 = getattr(mod, '_RESERVED_NAMES', None)
        _o3 = getattr(mod, '_PROFILE_NAME_RULE', None)
        if _o1 is not None:
            mod._suggest_profile_name = lambda name: fx.get('suggestion') or ''
        if _o2 is not None:
            mod._RESERVED_NAMES = set(fx.get('reserved') or [])
        if _o3 is not None:
            mod._PROFILE_NAME_RULE = fx.get('rule') or ''
        try:
            mod.validate_profile_name(fx.get('name') or '')
            return 'ok'
        except ValueError as _e:
            return f"RAISED:{_e}"
        finally:
            if _o1 is not None:
                mod._suggest_profile_name = _o1
            if _o2 is not None:
                mod._RESERVED_NAMES = _o2
            if _o3 is not None:
                mod._PROFILE_NAME_RULE = _o3

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
