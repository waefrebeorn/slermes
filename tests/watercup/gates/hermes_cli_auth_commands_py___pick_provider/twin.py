'''twin for batch59:_pick_provider.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/auth_commands.py'
    PY_FN = '_pick_provider'
    C_FN = 'auth59_pick_provider_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy
        import io as _io
        import contextlib as _ctx
        import hermes_cli.auth as _authmod
        import providers as _prov
        _oask, _ocrr, _oent, _oblt = mod._ask, mod.canonical_registry_rows, mod._get_custom_provider_entries, mod._builtin_provider_id
        _oal, _ols = _authmod._plugin_aliases, _authmod._load_auth_store
        _oun = _prov.unlisted_provider_names
        mod._ask = lambda *a, **k: fx.get('raw')
        mod.canonical_registry_rows = lambda: [('openrouter', None), ('nous', None)]
        _prov.unlisted_provider_names = lambda: set(fx.get('unlisted_ids') or [])
        mod._get_custom_provider_entries = lambda: _copy.deepcopy(fx.get('entries') or [])
        mod._builtin_provider_id = lambda n: (fx.get('builtin_map') or {}).get(n)
        _authmod._plugin_aliases = lambda: dict(fx.get('aliases') or {})
        _authmod._load_auth_store = lambda: {"credential_pool": {k: [1] for k in (fx.get('stored_keys') or [])}}
        try:
            with _ctx.redirect_stdout(_io.StringIO()):
                return mod._pick_provider(prefer_stored_pool=bool(fx.get('prefer_stored_pool')))
        except SystemExit:
            return "ERROR:SystemExit"
        finally:
            mod._ask, mod.canonical_registry_rows, mod._get_custom_provider_entries, mod._builtin_provider_id = _oask, _ocrr, _oent, _oblt
            _authmod._plugin_aliases, _authmod._load_auth_store = _oal, _ols
            _prov.unlisted_provider_names = _oun

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
