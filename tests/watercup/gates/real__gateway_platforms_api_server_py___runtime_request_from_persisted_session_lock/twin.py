'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/platforms/api_server.py'
    PY_FN='_runtime_request_from_persisted_session_lock'
    C_FN='cc698_runtime_request_from_persisted_session_lock_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types
        _r=mod.APIServerAdapter._runtime_request_from_persisted_session_lock(_types.SimpleNamespace(),None,{})
        return 'None' if _r is None else 'found'

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
