'''twin for batch403:_failure_streak_nudge.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'cron/scheduler.py'
    PY_FN = '_failure_streak_nudge'
    C_FN = 'cc403_failure_nudge_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy
        _o1 = getattr(mod, 'load_config', None)
        if _o1 is not None:
            def _load():
                if fx.get('raises'):
                    raise RuntimeError('x')
                return _copy.deepcopy(fx.get('cfg'))
            mod.load_config = _load
        try:
            return mod._failure_streak_nudge(_copy.deepcopy(fx.get('job') or {}))
        finally:
            if _o1 is not None:
                mod.load_config = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
