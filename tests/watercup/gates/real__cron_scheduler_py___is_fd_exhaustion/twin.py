'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='cron/scheduler.py'
    PY_FN='_is_fd_exhaustion'
    C_FN='cc457_is_fd_exhaustion_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        _gl=mod._is_fd_exhaustion.__globals__
        _o1=_gl.get('_is_fd_exhaustion_text')
        if _o1 is not None: _gl['_is_fd_exhaustion_text']=lambda s: bool(fx.get('text_hit'))
        try:
            if fx.get('is_oserror'):
                _e=OSError(int(fx.get('errno') or 0),'x')
            else:
                _e=RuntimeError('wrapped')
            return str(mod._is_fd_exhaustion(_e))
        finally:
            if _o1 is not None: _gl['_is_fd_exhaustion_text']=_o1

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
