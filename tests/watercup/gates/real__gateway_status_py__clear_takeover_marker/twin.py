'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/status.py'
    PY_FN='clear_takeover_marker'
    C_FN='cc547_clear_takeover_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import pathlib as _pl
        _o1=getattr(mod,'_get_takeover_marker_path',None); _o2=getattr(mod,'_unlink_quietly',None)
        _cap={}
        if _o1 is not None: mod._get_takeover_marker_path=lambda home=None: _pl.Path(fx.get('path') or '')
        if _o2 is not None: mod._unlink_quietly=lambda p: _cap.update(p=str(p))
        try:
            mod.clear_takeover_marker()
            return f"{_cap.get('p','')}|done"
        finally:
            if _o1 is not None: mod._get_takeover_marker_path=_o1
            if _o2 is not None: mod._unlink_quietly=_o2

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
