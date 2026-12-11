'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/plugins.py'
    PY_FN='PluginManager.discover_and_load'
    C_FN='cc851_discover_and_load_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import sys as _sys, types as _types, threading as _th
        from contextlib import contextmanager as _cm
        @_cm
        def _noop_scope(home):
            yield
        _key='agent.safe_worker_policy'; _old=_sys.modules.get(_key)
        _fake=_types.ModuleType(_key); _fake.__dict__.update(_old.__dict__ if _old is not None else {})
        _fake.safe_worker_enabled=lambda: False
        _sys.modules[_key]=_fake
        import agent as _agentpkg; _oldattr=getattr(_agentpkg,'safe_worker_policy',None); _agentpkg.safe_worker_policy=_fake
        _g=mod.PluginManager.discover_and_load.__globals__
        _olds={}
        for _k,_v in [('plugin_discovery_suppressed',lambda: False),('_plugin_home_scope',_noop_scope)]:
            _olds[_k]=_g.get(_k); _g[_k]=_v
        _self=_types.SimpleNamespace(_discovered=True,_discovery_lock=_th.RLock(),owner_home='x',_plugins={})
        try:
            mod.PluginManager.discover_and_load(_self)
            return 'done'
        finally:
            for _k in _olds: _g[_k]=_olds[_k]
            if _old is None: _sys.modules.pop(_key,None)
            else: _sys.modules[_key]=_old
            _agentpkg.safe_worker_policy=_oldattr

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
