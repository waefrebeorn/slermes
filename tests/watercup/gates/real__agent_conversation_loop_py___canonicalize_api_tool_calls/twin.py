'''twin for batch148:_canonicalize_api_tool_calls.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/conversation_loop.py'
    PY_FN = '_canonicalize_api_tool_calls'
    C_FN = 'cc148_canonicalize_api_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy
        import json as _j
        _o1 = mod._repair_tool_call_arguments
        mod._repair_tool_call_arguments = lambda a, name='?': (fx.get('repair_map') or {}).get(a, fx.get('repair_default') or '{}')
        _msgs = _copy.deepcopy(fx.get('api_messages') or [])
        try:
            mod._canonicalize_api_tool_calls(_msgs)
            return _j.dumps(_msgs, sort_keys=True)
        finally:
            mod._repair_tool_call_arguments = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
