'''twin for batch168:_resolve_dotpath.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/skill_utils.py'
    PY_FN = '_resolve_dotpath'
    C_FN = 'cc168_resolve_dotpath_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy
        _r = mod._resolve_dotpath(_copy.deepcopy(fx.get('config')), fx.get('dotted_key'))
        return str(_r)

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
