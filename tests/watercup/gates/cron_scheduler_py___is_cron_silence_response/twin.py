'''twin for batch378:_is_cron_silence_response.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'cron/scheduler.py'
    PY_FN = '_is_cron_silence_response'
    C_FN = 'cc378_silence_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import gateway.response_filters as _rf
        _o1 = getattr(_rf, 'is_autonomous_silence_response', None)
        if _o1 is not None:
            _rf.is_autonomous_silence_response = lambda text: bool(fx.get('silence'))
        try:
            return str(mod._is_cron_silence_response(fx.get('text') or ''))
        finally:
            if _o1 is not None:
                _rf.is_autonomous_silence_response = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
