'''twin for batch429:runtime_status_pid_is_live.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'gateway/status.py'
    PY_FN = 'runtime_status_pid_is_live'
    C_FN = 'cc429_runtime_pid_live_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        _o1 = getattr(mod, '_live_pid_from_record', None)
        if _o1 is not None:
            mod._live_pid_from_record = lambda r: 4242 if fx.get('live') else None
        try:
            return str(mod.runtime_status_pid_is_live({}))
        finally:
            if _o1 is not None:
                mod._live_pid_from_record = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
