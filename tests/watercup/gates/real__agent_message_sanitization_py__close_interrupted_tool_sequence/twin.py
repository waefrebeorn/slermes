'''twin for batch99:close_interrupted_tool_sequence.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/message_sanitization.py'
    PY_FN = 'close_interrupted_tool_sequence'
    C_FN = 'ms99_close_interrupted_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy
        import json as _j
        import agent.message_metadata as _mm
        _o = _mm.append_message
        _mm.append_message = lambda msgs, row: msgs.append(row)
        _msgs = _copy.deepcopy(fx.get('messages') or [])
        try:
            _found = mod.close_interrupted_tool_sequence(
                _msgs, fx.get('final_response'), stopped=bool(fx.get('stopped')))
            return f"{_found}|{_j.dumps(_msgs, sort_keys=True)}"
        finally:
            _mm.append_message = _o

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
