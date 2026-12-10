'''twin for batch226:_is_terminal_auth_failure.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/credential_pool.py'
    PY_FN = '_is_terminal_auth_failure'
    C_FN = 'cc226_is_terminal_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy
        _cls = None
        for _v in vars(mod).values():
            if isinstance(_v, type) and '_is_terminal_auth_failure' in vars(_v):
                _cls = _v
                break
        return _cls._is_terminal_auth_failure(object(), fx.get('status'),
                                             _copy.deepcopy(fx.get('error') or {}))

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
