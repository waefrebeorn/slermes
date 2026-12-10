'''twin for batch224:maybe_run_curator.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/curator.py'
    PY_FN = 'maybe_run_curator'
    C_FN = 'cc224_maybe_run_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy, json as _j
        _o1 = mod.should_run_now
        _o2 = mod.get_min_idle_hours
        _o3 = mod._claim_run
        _o4 = mod.run_curator_review
        _o5 = mod._release_run_claim
        mod.should_run_now = lambda: bool(fx.get('should_run'))
        mod.get_min_idle_hours = lambda: float(fx.get('min_hours') or 0)
        mod._claim_run = lambda: bool(fx.get('claim'))
        def _review(on_summary=None, trigger=None):
            if fx.get('review_raises'):
                raise RuntimeError('boom')
            return _copy.deepcopy(fx.get('review'))
        mod.run_curator_review = _review
        _released = []
        mod._release_run_claim = lambda: _released.append(True)
        try:
            _r = mod.maybe_run_curator(
                idle_for_seconds=None if fx.get('idle_null') else float(fx.get('idle_seconds') or 0))
            return f"{_j.dumps(_r, sort_keys=True) if _r is not None else 'None'}|{bool(_released)}"
        finally:
            mod.should_run_now = _o1
            mod.get_min_idle_hours = _o2
            mod._claim_run = _o3
            mod.run_curator_review = _o4
            mod._release_run_claim = _o5

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
