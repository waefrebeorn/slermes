'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/auth_nous.py'
    PY_FN='_read_shared_nous_state'
    C_FN='cc749_read_shared_nous_state_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        _old=mod.__dict__.get('_nous_shared_store_path')
        def _raise():
            raise RuntimeError('seat belt')
        mod.__dict__['_nous_shared_store_path']=_raise
        try:
            _r=mod._read_shared_nous_state()
            return 'None' if _r is None else str(_r)
        finally: mod.__dict__['_nous_shared_store_path']=_old

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
