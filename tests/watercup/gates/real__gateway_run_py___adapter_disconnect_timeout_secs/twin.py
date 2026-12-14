'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/run_adapters.py'
    PY_FN='GatewayRunner._adapter_disconnect_timeout_secs'
    C_FN='cc1002_adapter_disconnect_timeout_secs_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import os as _os
        _saved=_os.environ.pop('HERMES_GATEWAY_ADAPTER_DISCONNECT_TIMEOUT',None)
        try:
            _r=mod.GatewayRunner._adapter_disconnect_timeout_secs()
            return str(_r)
        finally:
            if _saved is not None: _os.environ['HERMES_GATEWAY_ADAPTER_DISCONNECT_TIMEOUT']=_saved

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
