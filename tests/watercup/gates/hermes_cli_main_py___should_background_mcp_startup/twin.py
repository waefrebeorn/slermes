'''twin for batch420:_should_background_mcp_startup.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/main.py'
    PY_FN = '_should_background_mcp_startup'
    C_FN = 'cc420_background_mcp_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import types as _types
        _o1 = getattr(mod, '_is_tui_chat_launch', None)
        if _o1 is not None:
            mod._is_tui_chat_launch = lambda args: bool(fx.get('is_tui'))
        _args = _types.SimpleNamespace(command=fx.get('command'))
        try:
            return str(mod._should_background_mcp_startup(_args))
        finally:
            if _o1 is not None:
                mod._is_tui_chat_launch = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
