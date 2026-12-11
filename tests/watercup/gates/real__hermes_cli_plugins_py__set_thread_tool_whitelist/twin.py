'''twin for batch395:set_thread_tool_whitelist.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/plugins.py'
    PY_FN = 'set_thread_tool_whitelist'
    C_FN = 'cc395_set_whitelist_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import json as _j
        _o1 = getattr(mod, '_thread_tool_whitelist', None)
        _allowed = set(fx.get('allowed')) if fx.get('allowed') is not None else None
        mod.set_thread_tool_whitelist(_allowed, fx.get('fmt') or '')
        _st = mod._thread_tool_whitelist
        _rendered = _j.dumps(sorted(_st.allowed)) if _st.allowed is not None else 'None'
        return f"{_rendered}|{_st.fmt}"

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
