'''twin for batch119:_attach_reference_guidance.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/moa_loop.py'
    PY_FN = '_attach_reference_guidance'
    C_FN = 'cc119_attach_guidance_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy
        import json as _j
        _msgs = _copy.deepcopy(fx.get('messages') or [])
        mod._attach_reference_guidance(_msgs, _copy.deepcopy(fx.get('guidance')))
        return _j.dumps(_msgs, sort_keys=True)

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
