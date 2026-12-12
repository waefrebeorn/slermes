'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='tools/approval.py'
    PY_FN='is_approval_bypass_active_for_session'
    C_FN='cc1324_is_approval_bypass_active_for_session_json'

    def call(self,inp,inputs,idx=0):
        import subprocess as _sp, sys as _sys
        _lines = [
            "import sys; sys.path.insert(0, r'C:/Users/eman5/hermes-agent')",
            "import tools.approval as mod",
            "try:",
            "    _r = mod.is_approval_bypass_active_for_session('nope_x')",
            "    print('OK:' + type(_r).__name__ + ':' + str(_r))",
            "except BaseException as _e:",
            "    print('ERR:' + type(_e).__name__)",
        ]
        _code = chr(10).join(_lines)
        try:
            _p = _sp.run([_sys.executable, '-c', _code], capture_output=True, text=True, timeout=25, cwd='C:/Users/eman5/hermes-agent')
            _hits = [l for l in _p.stdout.splitlines() if l.startswith('OK:') or l.startswith('ERR:')]
            _o = _hits[-1] if _hits else 'ERR:RuntimeError'
        except Exception:
            return 'ERROR:RuntimeError'
        if _o.startswith('ERR:'):
            return 'ERROR:' + _o[4:]
        _t, _v = _o[3:].split(':', 1)
        return _t

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
