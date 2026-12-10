'''twin for batch147:_provider_overflow_exhausted_result.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/conversation_loop.py'
    PY_FN = '_provider_overflow_exhausted_result'
    C_FN = 'cc147_overflow_exhausted_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import types as _types
        import copy as _copy
        import json as _j
        _o1 = mod._partial_turn_result
        _o2 = mod.site_copy
        _cap = {}
        def _fake(final, messages, api_call_count, **flags):
            _cap.update(final=final, messages=messages, count=api_call_count, flags=flags)
            return _cap
        mod._partial_turn_result = _fake
        mod.site_copy = lambda key, model=None: fx.get('site') or ''
        try:
            _agent = _types.SimpleNamespace(model='m1', log_prefix='[x] ',
                                            _flush_status_buffer=lambda: None,
                                            _persist_session=lambda msgs, hist: None)
            mod._provider_overflow_exhausted_result(_agent, _copy.deepcopy(fx.get('messages') or []), [],
                                                    fx.get('api_call_count') or 0, 999999, 3)
            _f = _cap.get('flags') or {}
            return f"{_cap.get('final')}|{_j.dumps(_cap.get('messages'), sort_keys=True)}|{_cap.get('count')}|{_f.get('failed')}|{_f.get('compression_exhausted')}|{_f.get('turn_exit_reason')}|{_f.get('failure_reason')}|{_f.get('failure_retryable')}"
        finally:
            mod._partial_turn_result = _o1
            mod.site_copy = _o2

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
