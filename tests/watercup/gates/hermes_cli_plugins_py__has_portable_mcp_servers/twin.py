'''twin for batch371:has_portable_mcp_servers.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/plugins.py'
    PY_FN = 'has_portable_mcp_servers'
    C_FN = 'cc371_has_portable_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        _mgr = mod.PluginManager.__new__(mod.PluginManager)
        _mgr._portable_mcp_servers = list(fx.get('servers') or [])
        return str(_mgr.has_portable_mcp_servers())

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
