'''twin for batch192:discover_uncovered_providers.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/proxy_sources/iron_proxy.py'
    PY_FN = 'discover_uncovered_providers'
    C_FN = 'cc192_uncovered_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy, json as _j
        import os as _os
        from unittest.mock import patch as _patch
        _env = fx.get('env') or {}
        with _patch.dict(_os.environ, _env, clear=True):
            _r = mod.discover_uncovered_providers(available_env_names=_copy.deepcopy(fx.get('names')))
        return _j.dumps(_r, sort_keys=True)

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
