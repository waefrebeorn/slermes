'''twin for batch54:unsuppress_credential_source.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/auth.py'
    PY_FN = 'unsuppress_credential_source'
    C_FN = 'auth54_unsuppress_credential_source_json'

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
            r = mod.unsuppress_credential_source(fx.get('provider_id') or '', fx.get('source') or '')
            import json as _j2
            return f"{r}|{_j2.dumps(_saved[0], sort_keys=True) if _saved else 'null'}"
        finally:
            mod._load_auth_store, mod._save_auth_store, mod._auth_store_lock = _ol, _osv, _olk

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
