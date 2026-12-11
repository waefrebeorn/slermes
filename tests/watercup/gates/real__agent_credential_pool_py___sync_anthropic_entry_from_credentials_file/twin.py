'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='agent/credential_pool.py'
    PY_FN='CredentialPool._sync_anthropic_entry_from_credentials_file'
    C_FN='cc1117_CredentialPool_sync_anthropic_entry_from_credentials_file_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types, warnings as _w
        _w.filterwarnings('ignore')
        _self=_types.SimpleNamespace()
        try:
            _r=mod.CredentialPool._sync_anthropic_entry_from_credentials_file(_self,_types.SimpleNamespace())
            return str(_r)
        except AttributeError:
            return 'ERROR:AttributeError'

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
