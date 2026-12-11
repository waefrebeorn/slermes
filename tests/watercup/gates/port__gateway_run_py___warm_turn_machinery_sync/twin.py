'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/run.py'
    PY_FN='_warm_turn_machinery_sync'
    C_FN='cc995_warm_turn_machinery_sync_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import sys as _sys, types as _types
        import hermes_cli.config as _cfg2
        _fakes={}
        _fakes['run_agent']=_types.ModuleType('run_agent')
        _sm=_types.ModuleType('tools.schemas'); _sm.get_tool_definitions=lambda **k: [1,2]; _fakes['tools.schemas']=_sm
        _saved={k:_sys.modules.get(k) for k in _fakes}
        _sys.modules.update(_fakes)
        _o1=_cfg2.load_config_readonly; _cfg2.load_config_readonly=lambda: {'agent':{'environment_probe':False}}
        _o2=getattr(mod,'_resolve_gateway_model_context',None)
        mod._resolve_gateway_model_context=lambda: _types.SimpleNamespace(model='m1',context_length=1,context_source='s1')
        try:
            _r=mod._warm_turn_machinery_sync()
            return str(_r)
        finally:
            _cfg2.load_config_readonly=_o1
            if _o2 is None: del mod._resolve_gateway_model_context
            else: mod._resolve_gateway_model_context=_o2
            for k,v in _saved.items():
                if v is None: _sys.modules.pop(k,None)
                else: _sys.modules[k]=v

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
