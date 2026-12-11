'''twin for batch406:__repr__.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/auxiliary_client.py'
    PY_FN = '__repr__'
    C_FN = 'cc406_fastlane_repr_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy
        return repr(mod.CompressionFastLane(bool(fx.get('certified')), _copy.deepcopy(fx.get('reasoning_config'))))

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
