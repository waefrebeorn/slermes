'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_state.py'
    PY_FN='SessionDB.get_session'
    C_FN='cc1058_is_telegram_session_linked_to_topic_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import warnings as _w
        _w.filterwarnings('ignore')
        try:
            _r=getattr(mod,'is_telegram_session_linked_to_topic')('')
            return str(_r)
        except AttributeError:
            return 'ERROR:AttributeError'

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
