'''twin for batch182:_resolve_api_key_provider.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/auxiliary_client.py'
    PY_FN = '_resolve_api_key_provider'
    C_FN = 'cc182_api_key_provider_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy
        import types as _types
        import hermes_cli.auth as _auth
        import hermes_cli.auth_plugin_providers as _bpp
        import providers as _pv
        _rows = []
        for _r in fx.get('rows') or []:
            _ns = _types.SimpleNamespace(auth_type=_r[1], name=_r[2], inference_base_url=_r[3])
            _rows.append((_r[0], _ns))
        _saved = []
        def _patch(obj, name, val):
            _saved.append((obj, name, getattr(obj, name, None)))
            setattr(obj, name, val)
        _patch(_bpp, 'canonical_registry_rows', lambda: list(_rows))
        _patch(mod, '_is_provider_unhealthy', lambda pid: bool((fx.get('unhealthy') or {}).get(pid)))
        _patch(_auth, 'is_provider_explicitly_configured', lambda pid: bool((fx.get('explicit') or {}).get(pid)))
        _anth = fx.get('anthropic')
        _patch(mod, '_try_anthropic', lambda: (object(), _anth[1]) if _anth else (None, None))
        _patch(_pv, 'get_provider_profile', lambda pid: _types.SimpleNamespace(ambient_credentials=bool((fx.get('ambient') or {}).get(pid))))
        _patch(mod, '_get_aux_model_for_provider', lambda pid: (fx.get('models') or {}).get(pid))
        def _pool(pid, model):
            _p = (fx.get('pool') or {}).get(pid)
            if not _p:
                return (False, None)
            return (bool(_p[0]), _p[1])
        _patch(mod, '_select_pool_entry', _pool)
        _patch(mod, '_pool_runtime_api_key', lambda entry: entry)
        _patch(mod, '_pool_runtime_base_url', lambda entry, default: (fx.get('pool') or {})[entry][2] if False else None)
        _patch(_auth, 'resolve_api_key_provider_credentials', lambda pid: {'api_key': ((fx.get('creds') or {}).get(pid) or [None, None])[0], 'base_url': ((fx.get('creds') or {}).get(pid) or [None, None])[1]})
        _patch(mod, '_normalize_main_runtime', lambda rt=None: _copy.deepcopy(fx.get('runtime') or {}))
        _patch(mod, '_to_openai_base_url', lambda u: (fx.get('base_urls') or {}).get(u, u))
        _patch(mod, '_api_key_profile_supplied_client', lambda pid, api_key=None, base_url=None, auxiliary_chain=False: (object() if fx.get('profile_client') else None))
        _patch(mod, 'base_url_host_matches', lambda u, h: False)
        _patch(mod, 'build_nvidia_nim_headers', lambda u: None)
        _patch(mod, '_route_client_headers', lambda u, pid: None)
        _patch(mod, '_profile_default_headers', lambda pid: None)
        _patch(mod, '_apply_user_default_headers', lambda h: h)
        _cap = {}
        def _create(api_key=None, base_url=None, **kw):
            _cap.update(api_key=api_key, base_url=base_url)
            return object()
        _patch(mod, '_create_openai_client', _create)
        _patch(mod, '_maybe_wrap_anthropic', lambda c, model, key, raw: _types.SimpleNamespace(marker=fx.get('wrapped_marker')))
        _patch(mod, '_tag_backend', lambda c, prov: c)
        try:
            _r = mod._resolve_api_key_provider()
            if _r[0] is None:
                return 'None|None'
            _mk = fx.get('wrapped_marker')
            if fx.get('profile_client'):
                _mk = fx.get('profile_client')
                return f"{_mk}|{_r[1]}|profile|{_cap.get('api_key')}|{_cap.get('base_url')}"
            return f"{_mk}|{_r[1]}|openai|{_cap.get('api_key')}|{_cap.get('base_url')}"
        finally:
            for _obj, _n, _v in reversed(_saved):
                setattr(_obj, _n, _v)

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
