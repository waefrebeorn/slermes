'''twin for batch157:_refresh_agent_tool_definitions.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/conversation_compression.py'
    PY_FN = '_refresh_agent_tool_definitions'
    C_FN = 'cc157_refresh_tools_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import types as _types
        import agent.tool_snapshot as _ts
        _o1 = _ts.refresh_agent_mcp_tools
        _ts.refresh_agent_mcp_tools = lambda agent, content_aware=False: fx.get('added')
        try:
            _r = mod._refresh_agent_tool_definitions(_types.SimpleNamespace())
            return str(_r)
        finally:
            _ts.refresh_agent_mcp_tools = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
