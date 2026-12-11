'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/plugins.py'
    PY_FN='set'
    C_FN='cc843_set_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import sys as _sys, types as _types
        from contextlib import contextmanager as _cm
        @_cm
        def _noop_lock(p):
            yield
        _key='utils'; _old=_sys.modules.get(_key)
        _fake=_types.ModuleType(_key); _fake.__dict__.update(_old.__dict__ if _old is not None else {})
        _fake.atomic_json_write=lambda *a,**k: None
        _sys.modules[_key]=_fake
        _g=mod.PluginState.set.__globals__
        _oldl=_g.get('_locked_plugin_state'); _g['_locked_plugin_state']=_noop_lock
        _self=_types.SimpleNamespace(path='x',quota_bytes=10**9,_read_unlocked=lambda: {},_validate_key=staticmethod(lambda k: None))
        try:
            mod.PluginState.set(_self,'k',1)
            return 'done'
        finally:
            _g['_locked_plugin_state']=_oldl
            if _old is None: _sys.modules.pop(_key,None)
            else: _sys.modules[_key]=_old

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
