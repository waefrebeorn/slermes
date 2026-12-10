'''twin for batch116:_slot_reasoning_config.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/moa_loop.py'
    PY_FN = '_slot_reasoning_config'
    C_FN = 'cc116_slot_reasoning_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        import copy as _copy
        import json as _j
        import hermes_constants as _hc
        _op = _hc.parse_reasoning_effort
        def _fake(v):
            if fx.get('parsed_raises'):
                raise RuntimeError('boom')
            return _copy.deepcopy(fx.get('parsed'))
        _hc.parse_reasoning_effort = _fake
        try:
            _r = self._mod._slot_reasoning_config({})
            return _j.dumps(_r, sort_keys=True) if _r is not None else 'None'
        finally:
            _hc.parse_reasoning_effort = _op

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
