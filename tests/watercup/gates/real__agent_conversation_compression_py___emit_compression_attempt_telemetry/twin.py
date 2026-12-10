'''twin for batch157:_emit_compression_attempt_telemetry.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/conversation_compression_telemetry.py'
    PY_FN = '_emit_compression_attempt_telemetry'
    C_FN = 'cc157_telemetry_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import types as _types
        import copy as _copy
        import time as _time
        _o1 = mod._attempt_seed
        _o2 = mod._log_attempt_record
        _o3 = mod.publish_attempt
        _o_m = _time.monotonic
        mod._attempt_seed = lambda agent, attempt_began=True, attempt_seed=None: _copy.deepcopy(fx.get('seed') or {})
        _logged = []
        mod._log_attempt_record = lambda payload: _logged.append(_copy.deepcopy(payload))
        mod.publish_attempt = lambda agent, payload: None
        import hermes_cli.observability.shared_metrics_events as _sme
        import hermes_cli.observability.shared_metrics_prepared_compaction as _pc
        _o4 = _sme.finish_compression_attempt
        _o5 = _pc.record_prepared_compaction
        _fin = []
        _prep = []
        _sme.finish_compression_attempt = lambda commit_status, failure_class, ctx, agent=None: _fin.append((commit_status, failure_class, ctx))
        _pc.record_prepared_compaction = lambda *a, **k: _prep.append(a)
        _time.monotonic = lambda: fx.get('monotonic') or 0
        if fx.get('has_compressor'):
            _comp = _types.SimpleNamespace(
                _last_compression_telemetry=_copy.deepcopy(fx.get('telemetry')),
                _last_summary_fallback_used=fx.get('fallback_attr'),
                _last_aux_model_failure_model=fx.get('aux_model'),
                context_length=fx.get('context_length'),
                prepared_compaction=_types.SimpleNamespace(spliced_attempt_id=fx.get('spliced_id')) if fx.get('state_present') else None)
            _agent = _types.SimpleNamespace(context_compressor=_comp)
        else:
            _agent = _types.SimpleNamespace()
        try:
            mod._emit_compression_attempt_telemetry(
                _agent, started_at=fx.get('started_at') or 0, commit_status=fx.get('commit_status') or '',
                split_status=fx.get('split_status') or '', failure_class=fx.get('failure_class'),
                commit_started_at=fx.get('commit_started_at'), include_last_telemetry=bool(fx.get('include_last')),
                history_rewritten=fx.get('history_rewritten'))
            import json as _j
            if not _logged:
                return 'EXC|'
            _f = _fin[0] if _fin else (None, None, None)
            return f"{_j.dumps(_logged[0], sort_keys=True)}|{_f[0]}|{_f[1]}|{_f[2]}|{len(_prep)}"
        finally:
            mod._attempt_seed = _o1
            mod._log_attempt_record = _o2
            mod.publish_attempt = _o3
            _time.monotonic = _o_m
            _sme.finish_compression_attempt = _o4
            _pc.record_prepared_compaction = _o5

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
