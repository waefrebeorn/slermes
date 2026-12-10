'''twin for batch225:run_curator_review.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/curator.py'
    PY_FN = 'run_curator_review'
    C_FN = 'cc225_run_review_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy, json as _j, types as _types, pathlib as _pl
        from datetime import datetime, timezone, timedelta
        import agent.curator_backup as _cb
        _notes = []
        def _on_summary(msg):
            _notes.append(msg)
        _saves = []
        _state_seq = [_copy.deepcopy(fx.get('state1') or {}), _copy.deepcopy(fx.get('state2_base') or {})]
        def _load_state():
            return _copy.deepcopy(_state_seq.pop(0)) if _state_seq else {}
        def _save_state(data):
            _d = _copy.deepcopy(data)
            if 'last_run_duration_seconds' in _d:
                _d['last_run_duration_seconds'] = fx.get('elapsed_str') or '<elapsed>'
            _saves.append(_d)
        _safe_seq = ([[{}] * int(fx.get('safe_len') or 0)] if fx.get('dry_run') else []) + [
                     _copy.deepcopy(fx.get('before_report') or []),
                     _copy.deepcopy(fx.get('after_report') or [])]
        def _safe_report():
            if _safe_seq:
                return _safe_seq.pop(0)
            return _copy.deepcopy(fx.get('after_report') or [])
        _post = []
        _metric = []
        _o = {}
        _o['gc'] = mod.get_consolidate
        _o['gh'] = mod.get_hermes_home
        _o['scr'] = mod._safe_curated_report
        _o['aat'] = mod.apply_automatic_transitions
        _o['ls'] = mod.load_state
        _o['ss'] = mod.save_state
        _o['cp'] = mod._consolidation_pass
        _o['wrr'] = mod._write_run_report
        _o['m'] = mod._record_run_metric
        _o['pcr'] = mod._notify_post_curator_run
        _o['dt'] = mod.datetime
        mod.get_consolidate = lambda: bool(fx.get('get_consolidate'))
        mod.get_hermes_home = lambda: _pl.Path(fx.get('home') or '')
        mod._safe_curated_report = _safe_report
        mod.apply_automatic_transitions = lambda now=None: _copy.deepcopy(fx.get('counts') or {})
        mod.load_state = _load_state
        mod.save_state = _save_state
        mod._consolidation_pass = lambda prefix, auto_summary, dry_run, before_names: (
            fx.get('final_summary') or '', _copy.deepcopy(fx.get('llm_meta') or {}))
        def _wrr(**kw):
            if fx.get('report_raises'):
                raise RuntimeError('boom')
            _p = fx.get('report_path')
            return _pl.Path(_p) if _p else None
        mod._write_run_report = _wrr
        def _metric_fn(trigger, dry_run, counts, before_report, after_report, llm_meta, hermes_home):
            _metric.append([trigger, dry_run, _copy.deepcopy(counts),
                            _copy.deepcopy(before_report), _copy.deepcopy(after_report),
                            _copy.deepcopy(llm_meta), str(hermes_home)])
        mod._record_run_metric = _metric_fn
        mod._notify_post_curator_run = lambda rp, dr: _post.append(f"{rp}|{dr}")
        class _FakeDT(datetime):
            _fixed = None
            @classmethod
            def now(cls, tz=None):
                return cls._fixed
        _fixed = datetime(2026, 12, 10, 1, 2, 3, tzinfo=timezone.utc)
        _FakeDT._fixed = _fixed
        mod.datetime = _FakeDT
        _snap_o = getattr(_cb, 'snapshot_skills', None)
        _prune_o = getattr(_cb, 'prune_old_snapshots', None)
        def _snap(reason=None):
            if fx.get('snap_raises'):
                raise RuntimeError('disk')
            _n = fx.get('snap_name')
            return _types.SimpleNamespace(name=_n) if _n else None
        if _snap_o is not None:
            _cb.snapshot_skills = _snap
        if _prune_o is not None:
            _cb.prune_old_snapshots = lambda: None
        try:
            _r = mod.run_curator_review(
                on_summary=_on_summary, synchronous=True,
                dry_run=bool(fx.get('dry_run')),
                consolidate=fx.get('consolidate_arg'),
                trigger=fx.get('trigger') or 'manual')
            return f"{_j.dumps(_r, sort_keys=True)}|{_j.dumps(_saves, sort_keys=True)}|{_j.dumps(_notes, sort_keys=True)}|{_post[0] if _post else 'MISSING'}|{_j.dumps(_metric, sort_keys=True)}"
        finally:
            mod.get_consolidate = _o['gc']
            mod.get_hermes_home = _o['gh']
            mod._safe_curated_report = _o['scr']
            mod.apply_automatic_transitions = _o['aat']
            mod.load_state = _o['ls']
            mod.save_state = _o['ss']
            mod._consolidation_pass = _o['cp']
            mod._write_run_report = _o['wrr']
            mod._record_run_metric = _o['m']
            mod._notify_post_curator_run = _o['pcr']
            mod.datetime = _o['dt']
            if _snap_o is not None:
                _cb.snapshot_skills = _snap_o
            if _prune_o is not None:
                _cb.prune_old_snapshots = _prune_o

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
