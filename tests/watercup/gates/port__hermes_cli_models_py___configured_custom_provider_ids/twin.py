'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/models.py'
    PY_FN='_configured_custom_provider_ids'
    C_FN='cc811_configured_custom_provider_ids_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import sys as _sys, types as _types
        _fakes={}
        _cfg=_types.ModuleType('hermes_cli.config'); _cfg.load_config=lambda: {}; _fakes['hermes_cli.config']=_cfg
        _pr=_types.ModuleType('hermes_cli.providers'); _pr.custom_provider_slug=lambda *a: 'x'; _fakes['hermes_cli.providers']=_pr
        _olds={}
        for _k,_v in _fakes.items(): _olds[_k]=_sys.modules.get(_k); _sys.modules[_k]=_v
        import hermes_cli as _pkg
        _oldattrs={}
        for _k,_v in [('config',_cfg),('providers',_pr)]: _oldattrs[_k]=getattr(_pkg,_k,None); setattr(_pkg,_k,_v)
        try:
            _r=mod._configured_custom_provider_ids()
            return '{'+', '.join(repr(x) for x in sorted(_r))+'}' if _r else 'set()'
        finally:
            for _k in _olds:
                if _olds[_k] is None: _sys.modules.pop(_k,None)
                else: _sys.modules[_k]=_olds[_k]
            for _k in _oldattrs: setattr(_pkg,_k,_oldattrs[_k])

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
