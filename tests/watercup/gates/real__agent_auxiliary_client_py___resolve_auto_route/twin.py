'''twin for batch182:_resolve_auto_route.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/auxiliary_client.py'
    PY_FN = '_resolve_auto_route'
    C_FN = 'cc182_auto_route_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy
        import types as _types
        import json as _j
        _saved = {}
        def _patch(name, val):
            _saved[name] = getattr(mod, name, None)
            setattr(mod, name, val)
        _tri = lambda v: tuple(v) if v is not None else None
        _patch('_normalize_main_runtime', lambda rt=None: _copy.deepcopy(fx.get('runtime') or {}))
        _patch('_warn_stale_openai_base_url', lambda provider: None)
        _patch('_main_route_target', lambda runtime, task=None: tuple(fx.get('target') or []))
        _patch('_try_main_provider_route', lambda p, m, b, k, mode: _tri(fx.get('routed')))
        _patch('_try_configured_fallback_chain', lambda task, prov, reason=None: ((object(), fx['fb1'][1], fx['fb1'][2]) if fx.get('fb1_client') else (None, None, fx['fb1'][2] if fx.get('fb1') else '')))
        _patch('_fallback_provider_from_label', lambda label: (fx['fb1'][2] if fx.get('fb1') else ''))
        _patch('_try_main_fallback_chain', lambda task, prov, reason=None: ((object(), fx['fb2'][1], fx['fb2'][2]) if fx.get('fb2_client') else (None, None, '')))
        _patch('_discovery_chain_allowed', lambda prov, task: bool(fx.get('discovery_allowed')))
        _patch('_try_discovery_chain', lambda: _tri(fx.get('discovery')))
        try:
            _r = mod._resolve_auto_route()
            _mk = lambda v: 'None' if v is None else fx.get('marker_of', 'CLIENT')
            _routed = fx.get('routed'); _fb1 = fx.get('fb1'); _fb2 = fx.get('fb2'); _disc = fx.get('discovery')
            if _r[0] is None:
                return 'None|None|'
            if _routed and _r[1] == _routed[1] and _r[2] == _routed[2]:
                return f"{_routed[0]}|{_r[1]}|{_r[2]}"
            if fx.get('fb1_client') and _fb1 and _r[1] == _fb1[1]:
                return f"{_fb1[0]}|{_r[1]}|{_r[2]}"
            if fx.get('fb2_client') and _fb2 and _r[1] == _fb2[1]:
                return f"{_fb2[0]}|{_r[1]}|{_r[2]}"
            if _disc and _r[1] == _disc[1]:
                return f"{_disc[0]}|{_r[1]}|{_r[2]}"
            return f"CLIENT|{_r[1]}|{_r[2]}"
        finally:
            for _n, _v in _saved.items():
                setattr(mod, _n, _v)

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
