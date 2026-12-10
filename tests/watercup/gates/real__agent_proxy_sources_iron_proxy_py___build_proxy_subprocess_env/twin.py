'''twin for batch193:_build_proxy_subprocess_env.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/proxy_sources/iron_proxy.py'
    PY_FN = '_build_proxy_subprocess_env'
    C_FN = 'cc193_build_subprocess_env_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import types as _types, copy as _copy, json as _j, os as _os
        from unittest.mock import patch as _patch
        _o1 = mod.allowlisted_env
        _o2 = mod.load_mappings
        _o3 = mod._refresh_secrets_from_bitwarden
        mod.allowlisted_env = lambda: _copy.deepcopy(fx.get('allowlisted') or {})
        mod.load_mappings = lambda: [_types.SimpleNamespace(real_env_name=m[0], alias_env_names=list(m[1])) for m in (fx.get('mappings') or [])]
        def _bw(env, needed, cfg, allow_fallback):
            env.update(_copy.deepcopy(fx.get('bw_mutation') or {}))
        mod._refresh_secrets_from_bitwarden = _bw
        try:
            with _patch.dict(_os.environ, fx.get('parent') or {}, clear=True):
                _r = mod._build_proxy_subprocess_env(extra_env=_copy.deepcopy(fx.get('extra_env')),
                                                     refresh_from_bitwarden=bool(fx.get('refresh')),
                                                     bitwarden_config=_copy.deepcopy(fx.get('bitwarden_config')))
            return _j.dumps(_r, sort_keys=True)
        finally:
            mod.allowlisted_env = _o1
            mod.load_mappings = _o2
            mod._refresh_secrets_from_bitwarden = _o3

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
