'''twin for gateway/platforms/base.py:resolve_channel_prompt.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'gateway/platforms/base.py'
    PY_FN = 'resolve_channel_prompt'
    C_FN = 'gw71_resolve_channel_prompt_json'
    NORM_NONE = True

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        import copy as _copy
        return self._mod.resolve_channel_prompt(_copy.deepcopy(fx.get('config_extra') or {}), fx.get('channel_id'), fx.get('parent_id'))

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
