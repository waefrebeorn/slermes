'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/gateway.py'
    PY_FN='refresh_systemd_unit_if_needed'
    C_FN='cc622_refresh_unit_if_needed_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        _g=mod.refresh_systemd_unit_if_needed.__globals__
        _saved=_g.get('get_systemd_unit_path')
        class _P:
            def exists(self): return bool(fx.get('exists'))
        _g['get_systemd_unit_path']=lambda system=False: _P()
        try: return str(mod.refresh_systemd_unit_if_needed())
        finally:
            if _saved is not None: _g['get_systemd_unit_path']=_saved

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
