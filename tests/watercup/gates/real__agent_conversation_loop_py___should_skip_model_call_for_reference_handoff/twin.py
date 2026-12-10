'''twin for batch143:_should_skip_model_call_for_reference_handoff.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/conversation_loop.py'
    PY_FN = '_should_skip_model_call_for_reference_handoff'
    C_FN = 'cc143_should_skip_handoff_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy
        import json as _j
        import agent.context_compressor_handoff_drive as _hd
        _oa = mod.append_message
        mod.append_message = lambda msgs, m: msgs.append(m)
        _od = _hd.reference_handoff_would_drive_next_model_call
        _hd.reference_handoff_would_drive_next_model_call = lambda msgs: bool(fx.get('drives'))
        _msgs = _copy.deepcopy(fx.get('messages') or [])
        try:
            _r = mod._should_skip_model_call_for_reference_handoff(_msgs, _copy.deepcopy(fx.get('user_message')))
            return f"{_r}|{_j.dumps(_msgs, sort_keys=True)}"
        finally:
            mod.append_message = _oa
            _hd.reference_handoff_would_drive_next_model_call = _od

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
