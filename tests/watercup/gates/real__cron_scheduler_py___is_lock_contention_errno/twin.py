'''twin for batch403:_is_lock_contention_errno.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'cron/scheduler.py'
    PY_FN = '_is_lock_contention_errno'
    C_FN = 'cc403_lock_errno_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import errno as _errno
        _o1 = getattr(mod, 'fcntl', None)
        _o2 = getattr(mod, 'msvcrt', None)
        mod.fcntl = object() if fx.get('has_fcntl') else None
        mod.msvcrt = object() if fx.get('has_msvcrt') else None
        _saved_errno = {}
        for _nm, _key in [('EWOULDBLOCK', 'ewouldblock'), ('EAGAIN', 'eagain'), ('EACCES', 'eacces'), ('EDEADLK', 'edeadlk')]:
            _saved_errno[_nm] = getattr(_errno, _nm, None)
            setattr(_errno, _nm, int(fx.get(_key) or 0))
        class _E(OSError):
            def __init__(self, no):
                self.errno = no
        try:
            return str(mod._is_lock_contention_errno(_E(fx.get('err_no'))))
        finally:
            for _nm, _v in _saved_errno.items():
                if _v is None:
                    try: delattr(_errno, _nm)
                    except AttributeError: pass
                else:
                    setattr(_errno, _nm, _v)
            mod.fcntl = _o1
            mod.msvcrt = _o2

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
