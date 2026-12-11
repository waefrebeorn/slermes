'''twin for batch430:mark_provider_active_if_unset.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/auth.py'
    PY_FN = 'mark_provider_active_if_unset'
    C_FN = 'cc430_mark_active_if_unset_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import contextlib as _cl
        _store = {}
        if fx.get('active') is not None:
            _store['active_provider'] = fx.get('active')
        _saved = {}
        _o1 = getattr(mod, '_auth_store_lock', None)
        if _o1 is not None:
            mod._auth_store_lock = lambda: _cl.nullcontext()
        _o2 = getattr(mod, '_load_auth_store', None)
        if _o2 is not None:
            mod._load_auth_store = lambda: _store
        _o3 = getattr(mod, '_save_auth_store', None)
        if _o3 is not None:
            def _save(s):
                _saved.update(s)
            mod._save_auth_store = _save
        try:
            mod.mark_provider_active_if_unset(fx.get('provider') or '')
            _r = _saved.get('active_provider', _store.get('active_provider'))
            return _r if isinstance(_r, str) else ''
        finally:
            if _o1 is not None:
                mod._auth_store_lock = _o1
            if _o2 is not None:
                mod._load_auth_store = _o2
            if _o3 is not None:
                mod._save_auth_store = _o3

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
