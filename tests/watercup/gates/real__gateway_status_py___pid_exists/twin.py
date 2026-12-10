'''twin for batch311:_pid_exists.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'gateway/status.py'
    PY_FN = '_pid_exists'
    C_FN = 'cc311_pid_exists_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import json as _j
        _calls = []
        def _stdlib(pid):
            _calls.append(['stdlib', pid])
            return bool(fx.get('exists'))
        _o1 = getattr(mod, 'pid_exists_stdlib', None)
        if _o1 is not None:
            mod.pid_exists_stdlib = _stdlib
        try:
            _r = mod._pid_exists(fx.get('pid'))
            return f"{_r}|{_j.dumps(_calls)}"
        finally:
            if _o1 is not None:
                mod.pid_exists_stdlib = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
