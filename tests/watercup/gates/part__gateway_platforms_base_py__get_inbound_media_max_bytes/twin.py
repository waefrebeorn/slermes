'''twin for gateway/platforms/base.py:get_inbound_media_max_bytes.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'gateway/platforms/base.py'
    PY_FN = 'get_inbound_media_max_bytes'
    C_FN = 'gw71_get_inbound_media_max_bytes_json'
    NORM_NONE = True

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy
        _o = mod._config_section
        mod._config_section = lambda name: _copy.deepcopy(fx.get('section'))
        try:
            return str(mod.get_inbound_media_max_bytes())
        finally:
            mod._config_section = _o

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
