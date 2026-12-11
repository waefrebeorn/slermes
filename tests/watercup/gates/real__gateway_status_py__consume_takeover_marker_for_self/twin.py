'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/status.py'
    PY_FN='consume_takeover_marker_for_self'
    C_FN='cc547_consume_takeover_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import pathlib as _pl
        _o1=getattr(mod,'_get_takeover_marker_path',None); _o2=getattr(mod,'_consume_pid_marker_for_self',None)
        if _o1 is not None: mod._get_takeover_marker_path=lambda: _pl.Path(fx.get('path') or '')
        if _o2 is not None: mod._consume_pid_marker_for_self=lambda path,ttl_s=0: bool(fx.get('result'))
        try: return str(mod.consume_takeover_marker_for_self())
        finally:
            if _o1 is not None: mod._get_takeover_marker_path=_o1
            if _o2 is not None: mod._consume_pid_marker_for_self=_o2

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
