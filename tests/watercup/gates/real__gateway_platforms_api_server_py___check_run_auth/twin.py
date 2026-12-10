'''twin for batch254:_check_run_auth.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'gateway/platforms/api_server.py'
    PY_FN = '_check_run_auth'
    C_FN = 'cc254_check_run_auth_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import types as _types, json as _j
        _Sub = type('Sub', (mod.APIServerAdapter,), {})
        _obj = _Sub.__new__(_Sub)
        _calls = []
        def _check(adapter, request, permission=None, _api_server=None):
            _calls.append([permission])
            return fx.get('result')
        _fake = _types.SimpleNamespace(_check_run_auth=_check)
        _o1 = getattr(mod, '_api_runs', None)
        mod._api_runs = _fake
        try:
            _r = _obj._check_run_auth(_types.SimpleNamespace(), permission=fx.get('permission') or '')
            return f"{_j.dumps(_calls, sort_keys=True)}|{_r if _r is not None else 'None'}"
        finally:
            if _o1 is not None:
                mod._api_runs = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
