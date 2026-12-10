'''twin for batch100:_repair_tool_call_arguments.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/message_sanitization.py'
    PY_FN = '_repair_tool_call_arguments'
    C_FN = 'mr100_repair_args_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        from agent.message_sanitization import _repair_tool_call_arguments as _f
        return _f(fx.get('raw_args') or '', fx.get('tool_name') or '?')

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
