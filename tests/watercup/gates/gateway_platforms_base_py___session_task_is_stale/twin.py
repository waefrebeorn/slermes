'''twin for batch70:BasePlatformAdapter._session_task_is_stale.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'gateway/platforms/base.py'
    PY_FN = 'BasePlatformAdapter._session_task_is_stale'
    C_FN = 'gw70_session_task_stale_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        from types import SimpleNamespace as _NS
        _cls = mod.BasePlatformAdapter
        _T = type('T', (_cls,), {m: (lambda *a, **k: None) for m in getattr(_cls, '__abstractmethods__', ())})
        obj = object.__new__(_T)
        _tasks = {}
        for _k, _v in (fx.get('tasks') or {}).items():
            _dv = _v.get('done') if isinstance(_v, dict) else None
            _tasks[_k] = _NS(done=(lambda _d=_dv: bool(_d)) if _dv is not None else None)
        obj._session_tasks = _tasks
        return obj._session_task_is_stale(fx.get('key') or '')

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
