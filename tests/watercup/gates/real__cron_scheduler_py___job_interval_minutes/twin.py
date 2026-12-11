'''twin for batch403:_job_interval_minutes.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'cron/scheduler.py'
    PY_FN = '_job_interval_minutes'
    C_FN = 'cc403_job_interval_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy
        _o1 = getattr(mod, '_cron_interval_minutes', None)
        if _o1 is not None:
            mod._cron_interval_minutes = lambda expr: fx.get('cron_result')
        try:
            _r = mod._job_interval_minutes(_copy.deepcopy(fx.get('job') or {}))
            return 'None' if _r is None else str(_r)
        finally:
            if _o1 is not None:
                mod._cron_interval_minutes = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
