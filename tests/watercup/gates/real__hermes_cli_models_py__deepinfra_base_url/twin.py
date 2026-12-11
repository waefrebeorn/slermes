'''twin for batch431:deepinfra_base_url.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/models.py'
    PY_FN = 'deepinfra_base_url'
    C_FN = 'cc431_deepinfra_base_url_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        _o1 = getattr(mod, '_provider_env', None)
        if _o1 is not None:
            mod._provider_env = lambda name: fx.get('env_base')
        _o2 = getattr(mod, '_DEEPINFRA_DEFAULT_BASE_URL', None)
        mod._DEEPINFRA_DEFAULT_BASE_URL = fx.get('default_base') or ''
        _sec = {'base_url': fx.get('section_base')} if fx.get('section_base') is not None else None
        try:
            return mod.deepinfra_base_url(_sec)
        finally:
            if _o1 is not None:
                mod._provider_env = _o1
            if _o2 is not None:
                mod._DEEPINFRA_DEFAULT_BASE_URL = _o2

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
