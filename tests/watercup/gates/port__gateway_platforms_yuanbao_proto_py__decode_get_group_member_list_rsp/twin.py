'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/platforms/yuanbao_proto.py'
    PY_FN='SessionDB.get_session'
    C_FN='cc1268_decode_get_group_member_list_rsp_json'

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
