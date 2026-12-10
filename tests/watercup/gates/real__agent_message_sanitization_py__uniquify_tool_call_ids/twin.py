'''twin for batch98:uniquify_tool_call_ids.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/message_sanitization.py'
    PY_FN = 'uniquify_tool_call_ids'
    C_FN = 'ms98_uniquify_ids_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy
        import json as _j
        _tcs = _copy.deepcopy(fx.get('tool_calls') or [])
        mod.uniquify_tool_call_ids(_tcs, fx.get('taken') or [])
        return _j.dumps(_tcs, sort_keys=True)

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
