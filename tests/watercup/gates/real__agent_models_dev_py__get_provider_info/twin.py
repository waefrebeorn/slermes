'''twin for batch206:get_provider_info.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/models_dev.py'
    PY_FN = 'get_provider_info'
    C_FN = 'cc206_provider_info_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy, json as _j
        _o1 = mod._models_dev_id
        _o2 = mod._registry_provider
        _o3 = mod._parse_provider_info
        mod._models_dev_id = lambda pid, config=None: _copy.deepcopy(fx.get('mdev_id'))
        mod._registry_provider = lambda mid, allow_network=True: _copy.deepcopy(fx.get('raw'))
        mod._parse_provider_info = lambda mid, raw: _copy.deepcopy(fx.get('parsed'))
        try:
            _r = mod.get_provider_info('openai')
            return 'None' if _r is None else _j.dumps(_r, sort_keys=True)
        finally:
            mod._models_dev_id = _o1
            mod._registry_provider = _o2
            mod._parse_provider_info = _o3

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
