'''twin for batch93:_openai_discovery_base_url.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/models.py'
    PY_FN = '_openai_discovery_base_url'
    C_FN = 'md93_discovery_base_url_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        _saves = []
        def _patch(name, val):
            _saves.append((name, getattr(mod, name)))
            setattr(mod, name, val)
        _patch('_provider_env', lambda name: fx.get('env_openai') or '')
        _patch('normalize_provider', lambda p=None: ((p or 'openrouter').strip().lower() or 'openrouter'))
        def _cfg():
            if fx.get('cfg_raises'):
                raise RuntimeError('cfgfail')
            return {'provider': fx.get('cfg_provider'), 'base_url': fx.get('cfg_base_url')}
        _patch('_get_model_config_dict', _cfg)
        try:
            return mod._openai_discovery_base_url(fx.get('provider') or '')
        finally:
            for _n, _v in reversed(_saves):
                setattr(mod, _n, _v)

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
