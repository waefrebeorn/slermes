'''twin for batch424:get_pre_tool_call_block_message.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/plugins.py'
    PY_FN = 'get_pre_tool_call_block_message'
    C_FN = 'cc424_pre_block_message_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        _o1 = getattr(mod, 'get_pre_tool_call_directive', None)
        if _o1 is not None:
            mod.get_pre_tool_call_directive = lambda tool_name, args, **kw: (fx.get('directive') or '', fx.get('message'))
        try:
            _r = mod.get_pre_tool_call_block_message('t', {})
            return _r if _r is not None else 'None'
        finally:
            if _o1 is not None:
                mod.get_pre_tool_call_directive = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
