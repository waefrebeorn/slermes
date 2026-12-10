'''twin for batch62:_snapshot_nous_pool_status.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/auth.py'
    PY_FN = '_snapshot_nous_pool_status'
    C_FN = 'auth62_snapshot_pool_status_json'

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
            return _NS(entries=lambda: list(_ents), has_credentials=lambda: bool(fx.get('has_credentials')))
        _olp = _cp.load_pool
        _cp.load_pool = _load_pool
        try:
            return mod._snapshot_nous_pool_status() if hasattr(mod, '_snapshot_nous_pool_status') else __import__('hermes_cli.auth_nous', fromlist=['_snapshot_nous_pool_status'])._snapshot_nous_pool_status()
        finally:
            _cp.load_pool = _olp

    def norm(self, c, result):
        import json as _j
        c.valstr(_j.dumps(result, sort_keys=True))


_t = _Twin()
trace = _t.trace
run = _t.run
