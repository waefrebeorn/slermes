'''twin for batch134:_resolve_direct_stale_timeout.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/chat_completion_helpers.py'
    PY_FN = '_resolve_direct_stale_timeout'
    C_FN = 'cc134_resolve_direct_stale_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import types as _types
        def _resolver(kwargs):
            if fx.get('resolver_raises'):
                raise RuntimeError('boom')
            return fx.get('resolver_value')
        _agent = _types.SimpleNamespace(
            _compute_non_stream_stale_timeout=(_resolver if fx.get('resolver_present') else None),
            api_mode=fx.get('api_mode'), base_url=fx.get('base_url'))
        _o1 = mod.is_local_endpoint
        _o2 = mod.estimate_request_context_tokens
        _o3 = mod.env_float
        mod.is_local_endpoint = lambda url: bool(fx.get('is_local'))
        mod.estimate_request_context_tokens = lambda kw: fx.get('est_tokens') or 0
        mod.env_float = lambda name, default=0.0: fx.get('hard_timeout') if fx.get('hard_timeout') is not None else default
        try:
            return str(mod._resolve_direct_stale_timeout(_agent, {}))
        finally:
            mod.is_local_endpoint = _o1
            mod.estimate_request_context_tokens = _o2
            mod.env_float = _o3

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
