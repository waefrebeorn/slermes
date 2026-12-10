'''twin for batch187:_profile_for_base_url.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/agent_runtime_helpers.py'
    PY_FN = '_profile_for_base_url'
    C_FN = 'cc187_profile_for_url_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import types as _types
        import providers as _pv
        _o1 = getattr(_pv, 'list_providers', None)
        def _list():
            if fx.get('list_raises'):
                raise RuntimeError('boom')
            return [_types.SimpleNamespace(name=c[0], base_url=c[1], hidden=bool(c[2])) for c in (fx.get('candidates') or [])]
        _pv.list_providers = _list
        try:
            _r = mod._profile_for_base_url(fx.get('base_url'))
            return 'None' if _r is None else str(_r.name)
        finally:
            if _o1 is not None:
                _pv.list_providers = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
