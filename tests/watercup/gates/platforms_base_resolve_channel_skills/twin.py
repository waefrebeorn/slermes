'''twin for gateway/platforms/base.py:resolve_channel_skills.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'gateway/platforms/base.py'
    PY_FN = 'resolve_channel_skills'
    C_FN = 'gw71_resolve_channel_skills_json'
    NORM_NONE = True

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        import copy as _copy
        _r = self._mod.resolve_channel_skills(_copy.deepcopy(fx.get('config_extra') or {}), fx.get('channel_id'), fx.get('parent_id'))
        import json as _j3
        return _j3.dumps(_r) if _r is not None else "null"

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
