'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='persistence/sqlite/_state/repair.py'
    PY_FN='_repair_backup_headroom_bytes'
    C_FN='cc1868_repair_backup_headroom_bytes_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types, warnings as _w
        _w.filterwarnings('ignore')
        _self=_types.SimpleNamespace()
        try:
            _r=mod._repair_backup_headroom_bytes(1)
            return str(_r)
        except BaseException as _e:
            return 'ERROR:'+type(_e).__name__

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
