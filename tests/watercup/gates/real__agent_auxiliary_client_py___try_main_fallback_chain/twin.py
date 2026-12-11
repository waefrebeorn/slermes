'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='agent/auxiliary_client.py'
    PY_FN='_try_main_fallback_chain'
    C_FN='cc861_try_main_fallback_chain_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import sys as _sys, types as _types
        _fakes={}
        _cfg=_types.ModuleType('hermes_cli.config'); _cfg.load_config_readonly=lambda: {}; _fakes['hermes_cli.config']=_cfg
        _fb=_types.ModuleType('hermes_cli.fallback_config'); _fb.get_fallback_chain=lambda cfg: []; _fakes['hermes_cli.fallback_config']=_fb
        _olds={}
        for _k,_v in _fakes.items():
            _olds[_k]=_sys.modules.get(_k); _sys.modules[_k]=_v
            _parent=_sys.modules.get(_k.rsplit('.',1)[0])
            if _parent is not None:
                _olds[_k+'@attr']=getattr(_parent,_k.rsplit('.',1)[1],None); setattr(_parent,_k.rsplit('.',1)[1],_v)
        try:
            _r=mod._try_main_fallback_chain('task1')
            return str(_r)
        finally:
            for _k in _fakes:
                if _olds[_k] is None: _sys.modules.pop(_k,None)
                else: _sys.modules[_k]=_olds[_k]
                _parent=_sys.modules.get(_k.rsplit('.',1)[0])
                if _parent is not None: setattr(_parent,_k.rsplit('.',1)[1],_olds[_k+'@attr'])

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
