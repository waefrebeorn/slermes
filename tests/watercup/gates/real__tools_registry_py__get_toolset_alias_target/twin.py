'''twin for batch432:get_toolset_alias_target.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'tools/registry.py'
    PY_FN = 'get_toolset_alias_target'
    C_FN = 'cc432_alias_target_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        _reg = mod.ToolRegistry.__new__(mod.ToolRegistry)
        import threading as _th
        _reg._lock = _th.Lock()
        _reg._toolset_aliases = dict(fx.get('aliases') or {})
        _r = _reg.get_toolset_alias_target(fx.get('alias') or '')
        return _r if _r is not None else 'None'

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
