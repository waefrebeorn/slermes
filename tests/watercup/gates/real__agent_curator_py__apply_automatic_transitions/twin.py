'''twin for batch221:apply_automatic_transitions.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/curator.py'
    PY_FN = 'apply_automatic_transitions'
    C_FN = 'cc221_auto_transitions_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy, json as _j, types as _types
        from datetime import datetime, timezone
        import tools.skill_usage as _su
        import tools.skill_lock as _sl
        _o1 = mod._cron_referenced_skills
        _o2 = mod._parse_iso
        _o3 = mod.get_stale_after_days
        _o4 = mod.get_archive_after_days
        _o5 = mod._archive_as_curator
        mod._cron_referenced_skills = lambda: set(fx.get('protected') or [])
        mod.get_stale_after_days = lambda: int(fx.get('stale_days') or 0)
        mod.get_archive_after_days = lambda: int(fx.get('archive_days') or 0)
        def _parse(ts):
            if ts is None:
                return None
            _v = (fx.get('parse_map') or {}).get(ts)
            return datetime.fromtimestamp(_v, tz=timezone.utc) if _v is not None else None
        mod._parse_iso = _parse
        mod._archive_as_curator = lambda u, name: bool((fx.get('archive_ok_map') or {}).get(name))
        _saved = {}
        for _n in ('curated_report', 'locked_skill_names', 'seed_record_if_missing', 'reanchor_clock', 'set_state'):
            _saved[_n] = getattr(_su, _n, None)
        _o_state = (_su.STATE_ACTIVE, _su.STATE_STALE, _su.STATE_ARCHIVED)
        _su.STATE_ACTIVE = fx.get('state_active') or 'active'
        _su.STATE_STALE = fx.get('state_stale') or 'stale'
        _su.STATE_ARCHIVED = fx.get('state_archived') or 'archived'
        _calls = []
        _su.curated_report = lambda: _copy.deepcopy(fx.get('rows') or [])
        _su.locked_skill_names = lambda: _copy.deepcopy(fx.get('locked_names'))
        _su.seed_record_if_missing = lambda name: _calls.append(['seed_record_if_missing', name])
        _su.reanchor_clock = lambda name: _calls.append(['reanchor_clock', name])
        _su.set_state = lambda name, state: _calls.append(['set_state', name, state])
        _o8 = getattr(_sl, 'is_locked_skill', None)
        if _o8 is not None:
            _sl.is_locked_skill = lambda name, locked: bool((fx.get('is_locked_map') or {}).get(name))
        _now = datetime.fromtimestamp(float(fx.get('now_ts') or 0), tz=timezone.utc)
        try:
            _r = mod.apply_automatic_transitions(now=_now)
            return f"{_j.dumps(_r, sort_keys=True)}|{_j.dumps(_calls, sort_keys=True)}"
        finally:
            mod._cron_referenced_skills = _o1
            mod._parse_iso = _o2
            mod.get_stale_after_days = _o3
            mod.get_archive_after_days = _o4
            mod._archive_as_curator = _o5
            for _n, _v in _saved.items():
                setattr(_su, _n, _v)
            _su.STATE_ACTIVE, _su.STATE_STALE, _su.STATE_ARCHIVED = _o_state
            if _o8 is not None:
                _sl.is_locked_skill = _o8

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
