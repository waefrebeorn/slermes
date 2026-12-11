'''twin for batch424:has_enabled_agent_plugin_mcp.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/plugins.py'
    PY_FN = 'has_enabled_agent_plugin_mcp'
    C_FN = 'cc424_has_agent_mcp_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        _o1 = getattr(mod.PluginManager, 'has_enabled_portable_mcp', None)
        if _o1 is not None:
            mod.PluginManager.has_enabled_portable_mcp = lambda self, raw: bool(fx.get('result'))
        try:
            return str(mod.has_enabled_agent_plugin_mcp({}))
        finally:
            if _o1 is not None:
                mod.PluginManager.has_enabled_portable_mcp = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
