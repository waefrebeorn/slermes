'''twin for batch403:_cron_inactivity_seconds.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'cron/scheduler.py'
    PY_FN = '_cron_inactivity_seconds'
    C_FN = 'cc403_inactivity_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        _o1 = getattr(mod, 'cron_env_setting', None)
        if _o1 is not None:
            mod.cron_env_setting = lambda name: fx.get('raw') or ''
        try:
            return str(mod._cron_inactivity_seconds())
        finally:
            if _o1 is not None:
                mod.cron_env_setting = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
