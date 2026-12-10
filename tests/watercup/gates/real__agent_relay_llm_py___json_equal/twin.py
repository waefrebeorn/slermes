'''twin for batch175:_json_equal.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/relay_llm.py'
    PY_FN = '_json_equal'
    C_FN = 'cc175_json_equal_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        _o1 = mod._canonical_json
        _side = [0]
        def _fake(value, encode=None):
            if fx.get('canon_raises'):
                raise TypeError('unserializable')
            _side[0] += 1
            return fx.get('canon_left') if _side[0] == 1 else fx.get('canon_right')
        mod._canonical_json = _fake
        try:
            return str(mod._json_equal('L', 'R'))
        finally:
            mod._canonical_json = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
