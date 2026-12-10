'''twin for batch60:CredentialPool._sync_device_code_entry_to_auth_store.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/credential_pool.py'
    PY_FN = 'CredentialPool._sync_device_code_entry_to_auth_store'
    C_FN = 'cp60_sync_device_code_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy
        import contextlib as _ctx
        import json as _fj
        e = fx.get('entry') or {}
        pool = mod.CredentialPool.__new__(mod.CredentialPool)
        pool.provider = fx.get('provider') or ''
        entry = mod.PooledCredential(
            provider=fx.get('provider') or '', id='e1', label='l', auth_type='oauth', priority=0,
            source=e.get('source') or '', access_token=e.get('access_token') or '',
            refresh_token=e.get('refresh_token'), expires_at=e.get('expires_at'),
            agent_key=e.get('agent_key'), agent_key_expires_at=e.get('agent_key_expires_at'),
            inference_base_url=e.get('inference_base_url'), last_refresh=e.get('last_refresh'),
            extra=_copy.deepcopy(e.get('extra') or {}))
        _saved = []
        _root = []
        def _load():
            if fx.get('load_raises'):
                raise RuntimeError('loadfail')
            return _copy.deepcopy(fx.get('store') or {})
        def _store_state(auth_store, provider_id, state, set_active=False):
            auth_store.setdefault('providers', {})[provider_id] = state
        _olk, _ols, _olw, _olsp, _olpp, _olgr, _olsp2 = mod._auth_store_lock, mod._load_auth_store, mod._load_provider_state_with_source, mod._store_provider_state, mod._save_auth_store, mod._global_auth_file_path, mod._same_path
        _opred = getattr(mod, 'singleton_predates_entry', None)
        mod._auth_store_lock = lambda: _ctx.nullcontext()
        mod._load_auth_store = _load
        mod._load_provider_state_with_source = lambda store, pid: (_copy.deepcopy(fx.get('state')), fx.get('source_path'))
        mod._store_provider_state = _store_state
        mod._save_auth_store = lambda s: _saved.append(s)
        mod._global_auth_file_path = lambda: fx.get('global_root')
        mod._same_path = lambda a, b: bool(fx.get('same_path'))
        mod._write_through_provider_state_to_global_root = lambda pid, state: _root.append(_copy.deepcopy(state))
        mod.singleton_predates_entry = lambda st, en: bool(fx.get('predates'))
        try:
            r = pool._sync_device_code_entry_to_auth_store(entry, spent=fx.get('spent'))
            return f"{r}|{_fj.dumps(_saved[0], sort_keys=True) if _saved else 'null'}|root={_fj.dumps(_root[0], sort_keys=True) if _root else 'null'}"
        finally:
            mod._auth_store_lock, mod._load_auth_store, mod._load_provider_state_with_source, mod._store_provider_state, mod._save_auth_store, mod._global_auth_file_path, mod._same_path = _olk, _ols, _olw, _olsp, _olpp, _olgr, _olsp2
            if _opred is not None:
                mod.singleton_predates_entry = _opred

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
