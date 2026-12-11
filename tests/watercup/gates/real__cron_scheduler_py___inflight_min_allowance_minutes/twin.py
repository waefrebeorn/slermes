'''twin for batch434:_inflight_min_allowance_minutes.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'cron/scheduler.py'
    PY_FN = '_inflight_min_allowance_minutes'
    C_FN = 'cc434_inflight_allowance_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        _o1 = getattr(mod, 'load_config', None)
        if _o1 is not None:
            mod.load_config = lambda: {'cron': {'inflight_max_minutes': fx.get('cfg_val')}}
        _o2 = getattr(mod, 'cron_env_setting', None)
        if _o2 is not None:
            mod.cron_env_setting = lambda name: fx.get('env_raw') or ''
        _o3 = getattr(mod, '_INFLIGHT_MIN_ALLOWANCE_MINUTES', None)
        mod._INFLIGHT_MIN_ALLOWANCE_MINUTES = float(fx.get('default') or 0)
        try:
            return str(mod._inflight_min_allowance_minutes())
        finally:
            if _o1 is not None:
                mod.load_config = _o1
            if _o2 is not None:
                mod.cron_env_setting = _o2
            if _o3 is not None:
                mod._INFLIGHT_MIN_ALLOWANCE_MINUTES = _o3

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
