'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/auth.py'
    PY_FN='_external_process_auth_evidence'
    C_FN='cc749_external_process_auth_evidence_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        _old=mod.__dict__.get('_credential_profile')
        mod.__dict__['_credential_profile']=lambda pid: None
        try:
            _r=mod._external_process_auth_evidence('xai',None)
            return str(tuple(_r))
        finally: mod.__dict__['_credential_profile']=_old

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
