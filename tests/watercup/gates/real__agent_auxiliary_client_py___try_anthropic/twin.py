'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='agent/auxiliary_client.py'
    PY_FN='_try_anthropic'
    C_FN='cc858_try_anthropic_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import sys as _sys, types as _types
        _olds={}
        for _k,_attrs in [('agent.anthropic_adapter',{'build_anthropic_client':lambda *a,**k: None}),('agent.anthropic_credentials',{'resolve_anthropic_token':lambda *a,**k: None})]:
            _olds[_k]=_sys.modules.get(_k)
            _fake=_types.ModuleType(_k); _fake.__dict__.update(_olds[_k].__dict__ if _olds[_k] is not None else {})
            for _an,_av in _attrs.items(): setattr(_fake,_an,_av)
            _sys.modules[_k]=_fake
            _parent=_sys.modules.get(_k.rsplit('.',1)[0])
            if _parent is not None:
                _olds[_k+'@attr']=getattr(_parent,_k.rsplit('.',1)[1],None); setattr(_parent,_k.rsplit('.',1)[1],_fake)
        try:
            _r=mod._try_anthropic()
            return str(_r)
        finally:
            for _k in ['agent.anthropic_adapter','agent.anthropic_credentials']:
                if _olds[_k] is None: _sys.modules.pop(_k,None)
                else: _sys.modules[_k]=_olds[_k]
                _parent=_sys.modules.get(_k.rsplit('.',1)[0])
                if _parent is not None: setattr(_parent,_k.rsplit('.',1)[1],_olds[_k+'@attr'])

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
