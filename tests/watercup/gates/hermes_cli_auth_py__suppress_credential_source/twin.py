'''twin for batch54:suppress_credential_source.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/auth.py'
    PY_FN = 'suppress_credential_source'
    C_FN = 'auth54_suppress_credential_source_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy
        import contextlib as _ctx
        _saved = []
        def _load():
            if fx.get('load_raises'):
                raise RuntimeError('loadfail')
            return _copy.deepcopy(fx.get('store') or {})
        _ol, _osv, _olk = mod._load_auth_store, mod._save_auth_store, mod._auth_store_lock
        mod._load_auth_store = _load
        mod._save_auth_store = lambda s: _saved.append(s)
        mod._auth_store_lock = lambda: _ctx.nullcontext()
        try:
            mod.suppress_credential_source(fx.get('provider_id') or '', fx.get('source') or '')
            return _saved[0] if _saved else None
        finally:
            mod._load_auth_store, mod._save_auth_store, mod._auth_store_lock = _ol, _osv, _olk

    def norm(self, c, result):
        import json as _j
        c.valstr(_j.dumps(result, sort_keys=True))


_t = _Twin()
trace = _t.trace
run = _t.run
