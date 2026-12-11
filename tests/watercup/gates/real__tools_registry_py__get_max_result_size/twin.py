'''twin for batch432:get_max_result_size.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'tools/registry.py'
    PY_FN = 'get_max_result_size'
    C_FN = 'cc432_max_result_size_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        _reg = mod.ToolRegistry.__new__(mod.ToolRegistry)
        _o1 = getattr(mod.ToolRegistry, '_attr', None)
        if _o1 is not None:
            mod.ToolRegistry._attr = lambda self, name, attr: fx.get('size')
        try:
            return str(_reg.get_max_result_size('tool1', fx.get('default')))
        finally:
            if _o1 is not None:
                mod.ToolRegistry._attr = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
