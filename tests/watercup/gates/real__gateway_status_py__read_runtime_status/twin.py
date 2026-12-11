'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/status.py'
    PY_FN='read_runtime_status'
    C_FN='cc558_read_runtime_status_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import json as _json, pathlib as _pl
        _o1=getattr(mod,'_read_json_file',None); _o2=getattr(mod,'_get_runtime_status_path',None)
        if _o1 is not None: mod._read_json_file=lambda path: fx.get('record')
        if _o2 is not None: mod._get_runtime_status_path=lambda: _pl.Path('C:/home/gateway_state.json')
        try: return _json.dumps(mod.read_runtime_status(),sort_keys=True)
        finally:
            if _o1 is not None: mod._read_json_file=_o1
            if _o2 is not None: mod._get_runtime_status_path=_o2

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
