'''twin for batch121:has_active_turn.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/relay_runtime.py'
    PY_FN = 'has_active_turn'
    C_FN = 'cc121_has_active_turn_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import threading as _th
        _cls = None
        for _c in vars(mod).values():
            if isinstance(_c, type) and hasattr(_c, 'has_active_turn'):
                _cls = _c
                break
        obj = object.__new__(_cls)
        obj._active_turns_lock = _th.Lock()
        obj._active_turns = {(e[0], e[1]): e[2] for e in (fx.get('entries') or [])}
        return str(obj.has_active_turn(profile_key=fx.get('profile_key') or '', session_id=fx.get('session_id') or ''))

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
