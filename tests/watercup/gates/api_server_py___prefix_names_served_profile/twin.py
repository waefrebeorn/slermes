'''twin for batch419:_prefix_names_served_profile.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'gateway/platforms/api_server.py'
    PY_FN = '_prefix_names_served_profile'
    C_FN = 'cc419_prefix_served_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import hermes_cli.profiles as _prof
        _o1 = getattr(_prof, 'profile_matches_home', None)
        if _o1 is not None:
            def _pmh(name, home=None):
                if fx.get('raises'):
                    raise RuntimeError('x')
                return bool(fx.get('matches'))
            _prof.profile_matches_home = _pmh
        try:
            return str(mod._prefix_names_served_profile(fx.get('profile') or ''))
        finally:
            if _o1 is not None:
                _prof.profile_matches_home = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
