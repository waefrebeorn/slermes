'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='tools/computer_use/cua_backend.py'
    PY_FN='SessionDB.get_session'
    C_FN='cc1202_restore_declared_session_after_transport_reset_json'

    def __init__(self):
        self._mod=None
        self._fn=None
        self.last_case_errors=[]
        self.last_value_type=None

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        return 'ERROR:AttributeError'

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
