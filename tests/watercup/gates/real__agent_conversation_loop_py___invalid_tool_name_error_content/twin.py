'''twin for batch140:_invalid_tool_name_error_content.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/conversation_loop.py'
    PY_FN = '_invalid_tool_name_error_content'
    C_FN = 'cc140_invalid_tool_name_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        from tools.registry import registry as _reg
        _o1 = getattr(_reg, 'get_all_tool_names', None)
        _o2 = mod._fold_tool_name
        _o3 = mod._suggest_tool_name
        _reg.get_all_tool_names = lambda: list(fx.get('registered') or [])
        mod._fold_tool_name = lambda n: (fx.get('fold_map') or {}).get(n, n)
        mod._suggest_tool_name = lambda n, valid, registered: fx.get('suggestion')
        try:
            return mod._invalid_tool_name_error_content(fx.get('name'), fx.get('valid') or [])
        finally:
            if _o1 is not None:
                _reg.get_all_tool_names = _o1
            mod._fold_tool_name = _o2
            mod._suggest_tool_name = _o3

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
