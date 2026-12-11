'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/models.py'
    PY_FN='_credential_fingerprint'
    C_FN='cc820_credential_fingerprint_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import sys as _sys, types as _types
        _fakes={}
        _a=_types.ModuleType('hermes_cli.auth'); _a.PROVIDER_REGISTRY={}; _fakes['hermes_cli.auth']=_a
        _pf=_types.ModuleType('hermes_cli.models_process_fingerprint'); _pf.process_catalog_identity=lambda p: (_types.SimpleNamespace(catalog_credential_files=[]),[]); _fakes['hermes_cli.models_process_fingerprint']=_pf
        _olds={}
        for _k,_v in _fakes.items():
            _olds[_k]=_sys.modules.get(_k); _sys.modules[_k]=_v
            _parent=_sys.modules.get(_k.rsplit('.',1)[0])
            _olds[_k+'@attr']=getattr(_parent,_k.rsplit('.',1)[1],None); setattr(_parent,_k.rsplit('.',1)[1],_v)
        try:
            _r=mod._credential_fingerprint('zzz-b820')
            return str(_r)
        finally:
            for _k in _fakes:
                if _olds[_k] is None: _sys.modules.pop(_k,None)
                else: _sys.modules[_k]=_olds[_k]
                _parent=_sys.modules.get(_k.rsplit('.',1)[0]); setattr(_parent,_k.rsplit('.',1)[1],_olds[_k+'@attr'])

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
