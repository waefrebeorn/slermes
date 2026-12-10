'''twin for batch380:validate_alias_name.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/profiles.py'
    PY_FN = 'validate_alias_name'
    C_FN = 'cc380_validate_alias_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        _o3 = getattr(mod, '_PROFILE_NAME_RULE', None)
        if _o3 is not None:
            mod._PROFILE_NAME_RULE = fx.get('rule') or ''
        try:
            mod.validate_alias_name(fx.get('name') or '')
            return 'ok'
        except ValueError as _e:
            return f"RAISED:{_e}"
        finally:
            if _o3 is not None:
                mod._PROFILE_NAME_RULE = _o3

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
