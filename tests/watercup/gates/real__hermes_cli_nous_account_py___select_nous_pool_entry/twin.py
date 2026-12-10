'''twin for hermes_cli/nous_account.py:_select_nous_pool_entry.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/nous_account.py'
    PY_FN = '_select_nous_pool_entry'
    C_FN = 'nf66_select_pool_entry_json'
    NORM_NONE = True

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import agent.credential_pool as _cp
        from types import SimpleNamespace as _NS
        def _load_pool(pid):
            if fx.get('load_raises'):
                raise RuntimeError('loadfail')
            if not fx.get('pool_present'):
                return None
            _ents = [_NS(**e) for e in (fx.get('entries') or [])]
            return _NS(has_credentials=lambda: bool(fx.get('has_credentials')), entries=lambda: list(_ents))
        _olp = _cp.load_pool
        _cp.load_pool = _load_pool
        try:
            _best = mod._select_nous_pool_entry()
            return getattr(_best, 'id', None) if _best is not None else None
        finally:
            _cp.load_pool = _olp

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
