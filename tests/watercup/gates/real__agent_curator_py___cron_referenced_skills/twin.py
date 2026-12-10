'''twin for batch220:_cron_referenced_skills.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/curator.py'
    PY_FN = '_cron_referenced_skills'
    C_FN = 'cc220_cron_refs_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import cron.jobs as _cj, json as _j
        _o1 = getattr(_cj, 'referenced_skill_names', None)
        def _refs():
            if fx.get('raises'):
                raise RuntimeError('boom')
            return set(fx.get('refs') or [])
        _cj.referenced_skill_names = _refs
        try:
            return _j.dumps(sorted(mod._cron_referenced_skills()), sort_keys=True)
        finally:
            if _o1 is not None:
                _cj.referenced_skill_names = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
