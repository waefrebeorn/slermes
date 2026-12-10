'''twin for batch222:_write_run_report.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/curator.py'
    PY_FN = '_write_run_report'
    C_FN = 'cc222_write_report_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy, json as _j, types as _types, pathlib as _pl
        from datetime import datetime, timezone
        import shutil as _shutil
        _root = _pl.Path(fx.get('root') or '')
        if _root.exists():
            _shutil.rmtree(_root)
        _root.mkdir(parents=True, exist_ok=True)
        if fx.get('existing_stamp'):
            (_root / (fx.get('stamp') or '')).mkdir(exist_ok=True)
        _o1 = mod._reports_root
        _o2 = mod._diff_and_classify
        _o3 = mod._rewrite_cron_refs
        _o4 = mod._write_file
        _o5 = mod._render_report_markdown
        _o6 = mod._by_name
        mod._reports_root = lambda: _root
        def _diff(before_names, after_names, tool_calls, final):
            return _types.SimpleNamespace(
                after_names=set(fx.get('diff_after') or []),
                removed=_copy.deepcopy(fx.get('diff_removed') or []),
                added=_copy.deepcopy(fx.get('diff_added') or []),
                consolidated=_copy.deepcopy(fx.get('diff_consolidated') or []),
                pruned=_copy.deepcopy(fx.get('diff_pruned') or []))
        mod._diff_and_classify = _diff
        mod._rewrite_cron_refs = lambda c, p: _copy.deepcopy(fx.get('cron_rewrites') or {})
        _writes = []
        def _wf(path, name, payload):
            _content = payload() if callable(payload) else _j.dumps(payload, sort_keys=True, default=str)
            _writes.append(f"{name}={_content}")
        mod._write_file = _wf
        mod._render_report_markdown = lambda p: '<rendered>'
        _started = datetime(2026, 12, 10, 1, 2, 3, tzinfo=timezone.utc)
        try:
            _r = mod._write_run_report(
                started_at=_started, elapsed_seconds=float(fx.get('elapsed') or 0),
                auto_counts=_copy.deepcopy(fx.get('auto_counts') or {}),
                auto_summary=fx.get('auto_summary') or '',
                before_report=_copy.deepcopy(fx.get('before_report') or []),
                before_names=set(fx.get('before_names') or []),
                after_report=_copy.deepcopy(fx.get('after_report') or []),
                llm_meta=_copy.deepcopy(fx.get('llm_meta') or {}))
            return f"{_r}|{'|'.join(_writes)}"
        finally:
            mod._reports_root = _o1
            mod._diff_and_classify = _o2
            mod._rewrite_cron_refs = _o3
            mod._write_file = _o4
            mod._render_report_markdown = _o5
            mod._by_name = _o6

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
