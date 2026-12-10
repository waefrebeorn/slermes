'''twin for batch205:_note_refresh_failure.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/models_dev.py'
    PY_FN = '_note_refresh_failure'
    C_FN = 'cc205_note_failure_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import time as _time
        _o1 = _time.time
        _o2 = mod._models_dev_retry_after
        _o3 = mod._MODELS_DEV_RETRY_DELAY
        mod._MODELS_DEV_RETRY_DELAY = fx.get('delay') or 300
        mod._models_dev_retry_after = float(fx.get('retry_before') or 0)
        _time.time = lambda: float(fx.get('now') or 0)
        try:
            mod._note_refresh_failure(Exception(fx.get('exc_str') or ''), where='test')
            return repr(mod._models_dev_retry_after)
        finally:
            _time.time = _o1
            mod._models_dev_retry_after = _o2
            mod._MODELS_DEV_RETRY_DELAY = _o3

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
