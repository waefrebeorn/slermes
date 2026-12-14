'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='tools/computer_use/cua_backend_session.py'
    PY_FN='set_transport_reset_callback'
    C_FN='cc1206_set_transport_reset_callback_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types, warnings as _w
        _w.filterwarnings('ignore')
        _self=_types.SimpleNamespace()
        try:
            _r=getattr(mod,'set_transport_reset_callback')(object())
            return str(_r)
        except Exception as _e:
            return 'ERROR:'+type(_e).__name__

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
