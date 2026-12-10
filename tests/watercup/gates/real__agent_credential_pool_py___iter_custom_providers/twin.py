'''twin for batch228:_iter_custom_providers.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/credential_pool.py'
    PY_FN = '_iter_custom_providers'
    C_FN = 'cc228_iter_providers_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy, json as _j
        import hermes_cli.config as _cfg
        _o1 = mod._load_config_safe
        _o2 = getattr(_cfg, 'get_compatible_custom_providers', None)
        mod._load_config_safe = lambda: _copy.deepcopy(fx.get('load_result'))
        def _compat(config):
            if fx.get('compat_raises'):
                raise RuntimeError('boom')
            return _copy.deepcopy(fx.get('compat'))
        if _o2 is not None:
            _cfg.get_compatible_custom_providers = _compat
        try:
            _r = list(mod._iter_custom_providers(_copy.deepcopy(fx.get('config'))))
            return _j.dumps([[n, e] for n, e in _r], sort_keys=True)
        finally:
            mod._load_config_safe = _o1
            if _o2 is not None:
                _cfg.get_compatible_custom_providers = _o2

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
