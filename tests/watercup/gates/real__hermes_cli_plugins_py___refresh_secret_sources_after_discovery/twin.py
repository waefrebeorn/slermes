'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/plugins.py'
    PY_FN='_refresh_secret_sources_after_discovery'
    C_FN='cc834_refresh_secret_sources_after_discovery_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import sys as _sys, types as _types
        _key='agent.secret_sources.registry'; _old=_sys.modules.get(_key)
        _fake=_types.ModuleType(_key); _fake.__dict__.update(_old.__dict__ if _old is not None else {})
        _fake.list_plugin_sources=lambda: []
        _sys.modules[_key]=_fake
        _parent=_sys.modules.get('agent.secret_sources')
        _oldattr=getattr(_parent,'registry',None) if _parent is not None else None
        if _parent is not None: _parent.registry=_fake
        try:
            mod.PluginManager._refresh_secret_sources_after_discovery(_types.SimpleNamespace(_plugin_secret_sources_reconciled=False))
            return 'done'
        finally:
            if _old is None: _sys.modules.pop(_key,None)
            else: _sys.modules[_key]=_old
            if _parent is not None: _parent.registry=_oldattr

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
