'''twin for batch220:_render_candidate_list.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/curator.py'
    PY_FN = '_render_candidate_list'
    C_FN = 'cc220_render_candidates_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import types as _types, copy as _copy
        _o1 = mod.get_disabled_skill_names
        _o2 = mod._cron_referenced_skills
        _su = mod.skill_usage
        _o3 = _su.curated_report
        _o4 = _su.is_bundled
        mod.get_disabled_skill_names = lambda: set(fx.get('disabled') or [])
        _su.curated_report = lambda: _copy.deepcopy(fx.get('rows') or [])
        _su.is_bundled = lambda name: name in (fx.get('bundled') or [])
        mod._cron_referenced_skills = lambda: set(fx.get('cron_refs') or [])
        try:
            return mod._render_candidate_list()
        finally:
            mod.get_disabled_skill_names = _o1
            mod._cron_referenced_skills = _o2
            _su.curated_report = _o3
            _su.is_bundled = _o4

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
