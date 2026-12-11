'''twin for batch409:cfg_get.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/config.py'
    PY_FN = 'cfg_get'
    C_FN = 'cc409_cfg_get_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy, json as _j
        _r = mod.cfg_get(_copy.deepcopy(fx.get('cfg')), *(fx.get('keys') or []), default=_copy.deepcopy(fx.get('default')))
        return _j.dumps(_r, sort_keys=True)

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
