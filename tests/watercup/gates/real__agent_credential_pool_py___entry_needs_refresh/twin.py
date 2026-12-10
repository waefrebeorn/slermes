'''twin for batch86:CredentialPool._entry_needs_refresh.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/credential_pool.py'
    PY_FN = 'CredentialPool._entry_needs_refresh'
    C_FN = 'cp86_entry_needs_refresh_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        from types import SimpleNamespace as _NS
        obj = object.__new__(mod.CredentialPool)
        obj.provider = fx.get('provider')
        _entry = _NS(auth_type=fx.get('auth_type'), access_token='tok')
        _saves = []
        def _patch(modobj, name, val):
            _saves.append((modobj, name, getattr(modobj, name)))
            setattr(modobj, name, val)
        _patch(mod, 'plugin_refresh_hook', lambda p: (object() if fx.get('plugin_hook') else None))
        _patch(mod, 'plugin_row_is_expiring', lambda e: bool(fx.get('plugin_expiring')))
        _patch(mod, '_codex_access_token_is_expiring', lambda tok, skew: bool(fx.get('codex_expiring')))
        _patch(mod.auth_mod, '_xai_access_token_is_expiring', lambda tok, skew: bool(fx.get('xai_expiring')))
        _patch(mod.auth_mod, '_xai_proactive_refresh_skew_seconds', lambda tok: 60.0)
        try:
            return str(obj._entry_needs_refresh(_entry))
        finally:
            for _mobj, _nm, _ov in reversed(_saves):
                setattr(_mobj, _nm, _ov)

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
