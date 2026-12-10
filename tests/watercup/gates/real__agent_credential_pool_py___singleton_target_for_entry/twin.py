'''twin for batch228:_singleton_target_for_entry.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/credential_pool.py'
    PY_FN = '_singleton_target_for_entry'
    C_FN = 'cc228_singleton_target_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import types as _types, pathlib as _pl
        import agent.anthropic_credentials as _ac
        _o1 = getattr(_ac, '_root_hermes_oauth_file', None)
        def _root():
            if fx.get('root_raises'):
                raise RuntimeError('boom')
            _p = fx.get('root_path')
            return _pl.Path(_p) if _p else None
        if _o1 is not None:
            _ac._root_hermes_oauth_file = _root
        _pool = _types.SimpleNamespace(_borrowed_root_ids=tuple(fx.get('borrowed_ids') or ()))
        _entry = _types.SimpleNamespace(source=fx.get('source'), id=fx.get('entry_id'))
        try:
            _r = mod._singleton_target_for_entry(_pool, _entry)
            return str(_r) if _r is not None else 'None'
        finally:
            if _o1 is not None:
                _ac._root_hermes_oauth_file = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
