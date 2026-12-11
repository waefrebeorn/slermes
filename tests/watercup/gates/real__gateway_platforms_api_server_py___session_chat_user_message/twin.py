'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/platforms/api_server.py'
    PY_FN='_session_chat_user_message'
    C_FN='cc698_session_chat_user_message_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types
        _old=mod.__dict__.get('_error_response')
        mod.__dict__['_error_response']=lambda *a,**k: 'err400'
        try:
            _r,_err=mod._session_chat_user_message({})
            return str(_r)+'|'+str(_err)
        finally: mod.__dict__['_error_response']=_old

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
