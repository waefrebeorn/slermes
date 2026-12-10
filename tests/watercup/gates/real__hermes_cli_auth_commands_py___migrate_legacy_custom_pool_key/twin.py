'''twin for batch60:_migrate_legacy_custom_pool_key.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/auth_commands.py'
    PY_FN = '_migrate_legacy_custom_pool_key'
    C_FN = 'auth60_migrate_legacy_json'
    NORM_NONE = True

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import hermes_cli.auth as _authmod
        import hermes_cli.models as _modelsmod
        import copy as _copy
        import contextlib as _ctx
        _saved = []
        def _load():
            if fx.get('load_raises'):
                raise RuntimeError('loadfail')
            return _copy.deepcopy(fx.get('store') or {})
        _ol, _osv, _olk = _authmod._load_auth_store, _authmod._save_auth_store, _authmod._auth_store_lock
        _ocmc = _modelsmod.clear_provider_models_cache
        _authmod._load_auth_store = _load
        _authmod._save_auth_store = lambda s: _saved.append(s)
        _authmod._auth_store_lock = lambda: _ctx.nullcontext()
        _modelsmod.clear_provider_models_cache = lambda k: None
        try:
            mod._migrate_legacy_custom_pool_key(fx.get('provider') or '', fx.get('legacy_key') or '')
            return _saved[0] if _saved else None
        finally:
            _authmod._load_auth_store, _authmod._save_auth_store, _authmod._auth_store_lock = _ol, _osv, _olk
            _modelsmod.clear_provider_models_cache = _ocmc

    def norm(self, c, result):
        import json as _j
        c.valstr(_j.dumps(result, sort_keys=True))


_t = _Twin()
trace = _t.trace
run = _t.run
