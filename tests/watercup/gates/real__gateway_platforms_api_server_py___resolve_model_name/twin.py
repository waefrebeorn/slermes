'''twin for batch439:_resolve_model_name.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'gateway/platforms/api_server.py'
    PY_FN = '_resolve_model_name'
    C_FN = 'cc439_resolve_model_name_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        _prof = __import__('hermes_cli.profiles', fromlist=['get_active_profile_name'])
        _o1 = getattr(_prof, 'get_active_profile_name', None)
        _prof.get_active_profile_name = lambda: fx.get('active_profile')
        _ms = __import__('hermes_cli.model_switch', fromlist=['resolve_effective_model'])
        _o2 = getattr(_ms, 'resolve_effective_model', None)
        _ms.resolve_effective_model = lambda explicit, profile_name, default: fx.get('effective') or ''
        try:
            return mod.APIServerAdapter._resolve_model_name('explicit-x')
        finally:
            if _o1 is not None:
                _prof.get_active_profile_name = _o1
            if _o2 is not None:
                _ms.resolve_effective_model = _o2

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
