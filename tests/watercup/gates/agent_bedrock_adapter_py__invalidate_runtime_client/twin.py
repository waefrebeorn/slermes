'''twin for batch202:invalidate_runtime_client.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/bedrock_adapter.py'
    PY_FN = 'invalidate_runtime_client'
    C_FN = 'cc202_invalidate_client_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy, json as _j
        import hermes_constants as _hc
        _o1 = _hc.get_hermes_home_override
        _o2 = _hc.hermes_home_key
        _o3 = mod._bedrock_clients_by_home
        _o4 = mod._bedrock_runtime_client_cache
        _hc.get_hermes_home_override = lambda: _copy.deepcopy(fx.get('override'))
        _hc.hermes_home_key = lambda: fx.get('home_key') or ''
        mod._bedrock_clients_by_home = {tuple(k): 1 for k in (fx.get('by_home_keys') or [])}
        mod._bedrock_runtime_client_cache = {tuple(k): 1 for k in (fx.get('runtime_keys') or [])}
        try:
            _r = mod.invalidate_runtime_client(fx.get('region') or '')
            _active = mod._bedrock_clients_by_home if fx.get('override') is not None else mod._bedrock_runtime_client_cache
            return f"{_r}|{_j.dumps([list(k) for k in _active.keys()], sort_keys=True)}"
        finally:
            _hc.get_hermes_home_override = _o1
            _hc.hermes_home_key = _o2
            mod._bedrock_clients_by_home = _o3
            mod._bedrock_runtime_client_cache = _o4

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
