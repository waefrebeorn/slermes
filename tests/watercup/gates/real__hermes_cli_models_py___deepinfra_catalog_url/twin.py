'''twin for batch431:_deepinfra_catalog_url.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/models.py'
    PY_FN = '_deepinfra_catalog_url'
    C_FN = 'cc431_deepinfra_catalog_url_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        _o1 = getattr(mod, '_provider_env', None)
        if _o1 is not None:
            mod._provider_env = lambda name: fx.get('env_base') if name == 'DEEPINFRA_BASE_URL' else None
        _o2 = getattr(mod, '_DEEPINFRA_DEFAULT_BASE_URL', None)
        mod._DEEPINFRA_DEFAULT_BASE_URL = fx.get('default_base') or ''
        _o3 = getattr(mod, '_DEEPINFRA_MODELS_QUERY', None)
        mod._DEEPINFRA_MODELS_QUERY = fx.get('query') or ''
        _cp = __import__('agent.credential_persistence', fromlist=['fingerprint_secret_value'])
        _o4 = getattr(_cp, 'fingerprint_secret_value', None)
        _cp.fingerprint_secret_value = lambda v: fx.get('fp')
        try:
            return str(mod._deepinfra_catalog_url())
        finally:
            if _o1 is not None:
                mod._provider_env = _o1
            if _o2 is not None:
                mod._DEEPINFRA_DEFAULT_BASE_URL = _o2
            if _o3 is not None:
                mod._DEEPINFRA_MODELS_QUERY = _o3
            if _o4 is not None:
                _cp.fingerprint_secret_value = _o4

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
