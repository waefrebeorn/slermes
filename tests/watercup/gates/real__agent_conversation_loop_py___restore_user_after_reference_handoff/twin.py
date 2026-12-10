'''twin for batch143:_restore_user_after_reference_handoff.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/conversation_loop.py'
    PY_FN = '_restore_user_after_reference_handoff'
    C_FN = 'cc143_restore_handoff_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy
        import json as _j
        _oa = mod.append_message
        mod.append_message = lambda msgs, m: msgs.append(m)
        _msgs = _copy.deepcopy(fx.get('messages') or [])
        try:
            _r = mod._restore_user_after_reference_handoff(_msgs, _copy.deepcopy(fx.get('user_message')))
            return f"{_r}|{_j.dumps(_msgs, sort_keys=True)}"
        finally:
            mod.append_message = _oa


    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
