'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/plugins.py'
    PY_FN='start_background_plugin_discovery'
    C_FN='cc849_start_background_plugin_discovery_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import sys as _sys, types as _types
        _key='agent.safe_worker_policy'; _old=_sys.modules.get(_key)
        _fake=_types.ModuleType(_key); _fake.__dict__.update(_old.__dict__ if _old is not None else {})
        _fake.safe_worker_enabled=lambda: False
        _sys.modules[_key]=_fake
        import agent as _agentpkg; _oldattr=getattr(_agentpkg,'safe_worker_policy',None); _agentpkg.safe_worker_policy=_fake
        _g=mod.start_background_plugin_discovery.__globals__
        _oldm=_g.get('get_plugin_manager'); _g['get_plugin_manager']=lambda: _types.SimpleNamespace(_discovered=True)
        try:
            mod.start_background_plugin_discovery()
            return 'done'
        finally:
            _g['get_plugin_manager']=_oldm
            if _old is None: _sys.modules.pop(_key,None)
            else: _sys.modules[_key]=_old
            _agentpkg.safe_worker_policy=_oldattr

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
