'''twin for batch322:clamp_reasoning_effort_to_supported.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/models.py'
    PY_FN = 'clamp_reasoning_effort_to_supported'
    C_FN = 'cc322_clamp_effort_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy
        _r = mod.clamp_reasoning_effort_to_supported(fx.get('effort'), _copy.deepcopy(fx.get('supported')))
        return str(_r) if _r is not None else 'None'

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
