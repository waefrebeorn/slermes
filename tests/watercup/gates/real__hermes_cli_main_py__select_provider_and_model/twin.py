'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/main.py'
    PY_FN='select_provider_and_model'
    C_FN='cc656_select_provider_and_model_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import sys as _sys, types as _types, io as _io, contextlib as _ctx
        _cfg=_types.ModuleType('hermes_cli.config'); _cfg.load_config=lambda: {'model': 'm1'}
        _models=_types.ModuleType('hermes_cli.models'); _models._PROVIDER_LABELS={}
        _mods={}
        for _n,_m in (('hermes_cli.config',_cfg),('hermes_cli.models',_models)):
            _mods[_n]=_sys.modules.get(_n); _sys.modules[_n]=_m
        _fn=mod.select_provider_and_model; _g=_fn.__globals__
        _saved={}
        def _patch(name,val):
            _saved[name]=_g.get(name); _g[name]=val
        _patch('_named_custom_provider_map',lambda config: {})
        _patch('_resolve_active_provider',lambda config,model_cfg,effective_provider,mp: None)
        _patch('_pick_provider',lambda config,active,labels,mp: None)
        try:
            with _ctx.redirect_stdout(_io.StringIO()):
                _fn(_types.SimpleNamespace())
            return 'done'
        finally:
            for _n,_v in _saved.items():
                if _v is not None: _g[_n]=_v
            for _n,_v in _mods.items():
                if _v is None: _sys.modules.pop(_n,None)
                else: _sys.modules[_n]=_v

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
