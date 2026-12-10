'''twin for batch376:tool_error.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'tools/registry.py'
    PY_FN = 'tool_error'
    C_FN = 'cc376_tool_error_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        _o1 = getattr(mod, '_bound_error_text', None)
        if _o1 is not None:
            mod._bound_error_text = lambda text: fx.get('bounded')
        try:
            return mod.tool_error(fx.get('message') or '', **dict(fx.get('extra') or {}))
        finally:
            if _o1 is not None:
                mod._bound_error_text = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
