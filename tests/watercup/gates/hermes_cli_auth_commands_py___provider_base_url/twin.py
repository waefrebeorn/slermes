'''twin for batch54:_provider_base_url.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/auth_commands.py'
    PY_FN = '_provider_base_url'
    C_FN = 'auth54_provider_base_url_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import sys as _sys
        from types import SimpleNamespace as _NS
        _cp = _sys.modules['agent.credential_pool']
        _oc = mod._configured_provider_entry
        _og = _cp._get_custom_provider_config
        _oreg = mod.PROVIDER_REGISTRY
        import copy as _copy
        mod._configured_provider_entry = lambda p: _copy.deepcopy(fx.get('configured'))
        _cp._get_custom_provider_config = lambda p: _copy.deepcopy(fx.get('custom_config'))
        mod.PROVIDER_REGISTRY = {k: _NS(inference_base_url=v) for k, v in (fx.get('registry') or {}).items()}
        try:
            return mod._provider_base_url(fx.get('provider') or '')
        finally:
            mod._configured_provider_entry = _oc
            _cp._get_custom_provider_config = _og
            mod.PROVIDER_REGISTRY = _oreg

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
