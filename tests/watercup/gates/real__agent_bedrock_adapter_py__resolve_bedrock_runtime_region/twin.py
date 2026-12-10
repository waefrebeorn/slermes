'''twin for batch200:resolve_bedrock_runtime_region.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/bedrock_adapter.py'
    PY_FN = 'resolve_bedrock_runtime_region'
    C_FN = 'cc200_resolve_region_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy
        import hermes_cli.config as _cfg
        _o1 = _cfg.load_config_readonly
        _o2 = mod.resolve_bedrock_region
        def _load():
            if fx.get('disk_raises'):
                raise RuntimeError('boom')
            return _copy.deepcopy(fx.get('disk_config'))
        _cfg.load_config_readonly = _load
        mod.resolve_bedrock_region = lambda: fx.get('fallback_region') or ''
        try:
            return mod.resolve_bedrock_runtime_region(_copy.deepcopy(fx.get('config')))
        finally:
            _cfg.load_config_readonly = _o1
            mod.resolve_bedrock_region = _o2

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
