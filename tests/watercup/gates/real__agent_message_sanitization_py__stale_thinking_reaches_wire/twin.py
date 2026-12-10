'''twin for batch98:stale_thinking_reaches_wire.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/message_sanitization.py'
    PY_FN = 'stale_thinking_reaches_wire'
    C_FN = 'ms98_stale_thinking_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        from types import SimpleNamespace as _NS
        import agent.anthropic_thinking_policy as _atp
        _saves = []
        def _patch(obj, name, val):
            _saves.append((obj, name, getattr(obj, name)))
            setattr(obj, name, val)
        _patch(_atp, 'native_anthropic_preserves_prior_thinking', lambda bu, m: bool(fx.get('anthropic_preserves')))
        _patch(mod, 'needs_reasoning_echo', lambda p, m, b: bool(fx.get('needs_echo')))
        _patch(mod, 'reasoning_replay_route', lambda *a, **k: _NS(
            pad=bool(fx.get('route_pad')),
            carriers=None if fx.get('route_carriers') is None else frozenset(fx.get('route_carriers'))))
        try:
            return str(mod.stale_thinking_reaches_wire(fx.get('api_mode'), fx.get('provider'), fx.get('model'), fx.get('base_url')))
        finally:
            for _o, _n, _v in reversed(_saves):
                setattr(_o, _n, _v)

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
