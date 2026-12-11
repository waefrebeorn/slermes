'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/run.py'
    PY_FN='GatewayRunner._warn_if_docker_media_delivery_is_risky'
    C_FN='cc991_warn_if_docker_media_delivery_is_risky_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types, os as _os
        _saved=_os.environ.pop('TERMINAL_ENV',None)
        _self=_types.SimpleNamespace()
        try:
            _r=mod.GatewayRunner._warn_if_docker_media_delivery_is_risky(_self)
            return str(_r)
        finally:
            if _saved is not None: _os.environ['TERMINAL_ENV']=_saved

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
