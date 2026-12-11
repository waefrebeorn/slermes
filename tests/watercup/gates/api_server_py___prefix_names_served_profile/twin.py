'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/platforms/api_server.py'
    PY_FN='_prefix_names_served_profile'
    C_FN='cc533_prefix_served_profile_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import sys as _sys, types as _types
        _fake=_types.ModuleType('hermes_cli.profiles')
        def _pmh(profile):
            if fx.get('raises'): raise RuntimeError('x')
            return bool(fx.get('matches'))
        _fake.profile_matches_home=_pmh
        _saved=_sys.modules.get('hermes_cli.profiles'); _sys.modules['hermes_cli.profiles']=_fake
        try: return str(mod._prefix_names_served_profile('work'))
        finally:
            if _saved is None: _sys.modules.pop('hermes_cli.profiles',None)
            else: _sys.modules['hermes_cli.profiles']=_saved

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
