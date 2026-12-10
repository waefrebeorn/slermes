'''twin for batch97:reapply_reasoning_echo.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/message_sanitization.py'
    PY_FN = 'reapply_reasoning_echo'
    C_FN = 'ms97_reapply_echo_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy
        import json as _j
        _msgs = _copy.deepcopy(fx.get('messages') or [])
        _carriers = None if fx.get('carriers') is None else frozenset(fx.get('carriers'))
        _changed = mod.reapply_reasoning_echo(_msgs, bool(fx.get('pad')), _carriers)
        return f"{_changed}|{_j.dumps(_msgs, sort_keys=True)}"

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
