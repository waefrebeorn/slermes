'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/main.py'
    PY_FN='_guard_noninteractive_user_config'
    C_FN='cc465_guard_noninteractive_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types
        _cfg=__import__('hermes_cli.config',fromlist=['require_parseable_user_config','InvalidUserConfigError'])
        _o1=getattr(_cfg,'require_parseable_user_config',None)
        def _req(ignore_user_config=False):
            if not fx.get('valid'): raise _cfg.InvalidUserConfigError('bad config')
        _cfg.require_parseable_user_config=_req
        _args=_types.SimpleNamespace(_noninteractive_config_validated=bool(fx.get('validated')),oneshot=fx.get('oneshot'),query=fx.get('query'),ignore_user_config=bool(fx.get('ignore')),safe_mode=bool(fx.get('safe')))
        try:
            mod._guard_noninteractive_user_config(_args)
            return f"OK|{bool(getattr(_args,'_noninteractive_config_validated',False))}"
        except SystemExit as _e:
            return f"EXIT{_e.code}|{bool(getattr(_args,'_noninteractive_config_validated',False))}"
        finally:
            if _o1 is not None: _cfg.require_parseable_user_config=_o1

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
