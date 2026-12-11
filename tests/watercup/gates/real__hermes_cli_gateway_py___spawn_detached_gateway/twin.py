'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/gateway.py'
    PY_FN='_spawn_detached_gateway'
    C_FN='cc628_spawn_detached_gateway_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types, sys as _sys
        _fake=_types.ModuleType('terminal_backends.local')
        _fake.gateway_child_env=lambda home: {}
        _saved=_sys.modules.get('terminal_backends.local'); _sys.modules['terminal_backends.local']=_fake
        class _FP:
            def __truediv__(self,other): return self
            def mkdir(self,parents=False,exist_ok=False): pass
        _g=mod._spawn_detached_gateway.__globals__
        _saved2={}
        def _patch(name,val):
            _saved2[name]=_g.get(name); _g[name]=val
        _patch('_gw',lambda: _types.SimpleNamespace(get_hermes_home=lambda: _FP()))
        def _open(*a,**k):
            if fx.get('fail_open'): raise OSError('no log')
            raise OSError('no log')
        _patch('open',_open)
        try: return str(mod._spawn_detached_gateway())
        finally:
            for _n,_v in _saved2.items():
                if _v is not None: _g[_n]=_v
            if _saved is None: _sys.modules.pop('terminal_backends.local',None)
            else: _sys.modules['terminal_backends.local']=_saved

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
