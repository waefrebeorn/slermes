'''twin for batch165:_retry_compression_on_fallback_chain.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/conversation_compression.py'
    PY_FN = '_retry_compression_on_fallback_chain'
    C_FN = 'cc165_retry_chain_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import types as _types
        import copy as _copy
        import json as _j
        _o1 = mod._stall_retry_routes
        _o2 = mod._run_pinned_compression_retry
        mod._stall_retry_routes = lambda escalate=False: list(fx.get('routes') or [])
        _seq = list(fx.get('recovered_seq') or [])
        _tried = []
        def _pinned(route, **kw):
            _tried.append(route)
            _v = _seq.pop(0) if _seq else None
            return _copy.deepcopy(_v)
        mod._run_pinned_compression_retry = _pinned
        _agent = None
        if fx.get('hard_cancel_set') is not None:
            _agent = _types.SimpleNamespace(_hard_interrupt_requested=_types.SimpleNamespace(is_set=lambda: bool(fx.get('hard_cancel_set'))))
        try:
            _r = mod._retry_compression_on_fallback_chain(
                worker=lambda fence: ([], ''), messages=[], system_prompt_fallback='sys',
                idle_timeout_seconds=1.0, total_ceiling_seconds=2.0, precommit_deadline_monotonic=0.0,
                telemetry_agent=_agent, escalate_deterministic=bool(fx.get('escalate')))
            return f"{_j.dumps(_r, sort_keys=True)}|{','.join(_tried)}|{fx.get('hard_cancel_set')}"
        finally:
            mod._stall_retry_routes = _o1
            mod._run_pinned_compression_retry = _o2

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
