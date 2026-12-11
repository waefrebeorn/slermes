'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/auth.py'
    PY_FN='_reset_config_provider'
    C_FN='cc754_reset_config_provider_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import pathlib as _pl
        _olds={}
        for _k,_v in [('get_config_path',lambda: _pl.Path('config.yaml')),('config_exists',lambda p: False)]:
            _olds[_k]=mod.__dict__.get(_k); mod.__dict__[_k]=_v
        try:
            _r=mod._reset_config_provider()
            return str(_r).replace(chr(92),'/')
        finally:
            for _k in _olds: mod.__dict__[_k]=_olds[_k]

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
