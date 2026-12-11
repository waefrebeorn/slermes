'''twin for batch434:_is_interrupted.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'cron/scheduler.py'
    PY_FN = '_is_interrupted'
    C_FN = 'cc434_is_interrupted_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        _o1 = getattr(mod, '_inflight_key', None)
        if _o1 is not None:
            mod._inflight_key = lambda jid: 'key1'
        _o2 = getattr(mod, '_interrupted_job_ids', None)
        _s = set()
        if fx.get('key_present'):
            _s.add('key1')
        if fx.get('token_present') and fx.get('token') is not None:
            _s.add(fx.get('token'))
        mod._interrupted_job_ids = _s
        try:
            return str(mod._is_interrupted('job1', fx.get('token')))
        finally:
            if _o1 is not None:
                mod._inflight_key = _o1
            if _o2 is not None:
                mod._interrupted_job_ids = _o2

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
