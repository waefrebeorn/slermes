'''twin for batch197:discover_provider_mappings.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/proxy_sources/iron_proxy.py'
    PY_FN = 'discover_provider_mappings'
    C_FN = 'cc197_discover_mappings_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy, json as _j
        _o1 = mod._BEARER_PROVIDERS
        _o2 = mod._HEADER_AUTH_PROVIDERS
        _o3 = mod.mint_proxy_token
        mod._BEARER_PROVIDERS = {r[0]: tuple(r[1]) for r in (fx.get('bearer') or [])}
        mod._HEADER_AUTH_PROVIDERS = {r[0]: {'hosts': list(r[1]), 'match_headers': list(r[2]), 'aliases': list(r[3])} for r in (fx.get('header') or [])}
        mod.mint_proxy_token = lambda prefix: f"minted:{prefix}"
        try:
            from dataclasses import asdict as _asdict
            _r = mod.discover_provider_mappings(available_env_names=_copy.deepcopy(fx.get('names')))
            return _j.dumps([_asdict(m) for m in _r], sort_keys=True)
        finally:
            mod._BEARER_PROVIDERS = _o1
            mod._HEADER_AUTH_PROVIDERS = _o2
            mod.mint_proxy_token = _o3

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
