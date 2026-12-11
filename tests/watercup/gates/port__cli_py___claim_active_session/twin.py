'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='cli.py'
    PY_FN='_claim_active_session'
    C_FN='cc492_claim_active_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import sys as _sys, types as _types
        _fake=_types.ModuleType('hermes_cli.active_sessions')
        def _acquire(session_id=None,surface=None,config=None,metadata=None):
            if fx.get('acquire_raises'): raise RuntimeError('x')
            return ('lease1', fx.get('message'))
        _fake.try_acquire_active_session=_acquire
        _fake.format_refusal_stderr=lambda m: m
        _saved=_sys.modules.get('hermes_cli.active_sessions'); _sys.modules['hermes_cli.active_sessions']=_fake
        _obj=mod.HermesCLI.__new__(mod.HermesCLI)
        _obj._active_session_lease='x' if fx.get('has_lease') else None
        _obj.session_id='s1'; _obj.config={}; _obj._console_print=lambda s: None
        try: return str(_obj._claim_active_session())
        finally:
            if _saved is None: _sys.modules.pop('hermes_cli.active_sessions',None)
            else: _sys.modules['hermes_cli.active_sessions']=_saved

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
