'''twin for batch192:_pid_proc_starttime.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/proxy_sources/iron_proxy.py'
    PY_FN = '_pid_proc_starttime'
    C_FN = 'cc192_pid_starttime_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        _o1 = mod.Path
        class _FakePath:
            def __init__(self, p):
                self._p = p
            def read_text(self, encoding=None):
                if fx.get('missing'):
                    raise OSError('no proc')
                return fx.get('stat_text') or ''
        mod.Path = _FakePath
        try:
            _r = mod._pid_proc_starttime(123)
            return 'None' if _r is None else str(_r)
        finally:
            mod.Path = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
