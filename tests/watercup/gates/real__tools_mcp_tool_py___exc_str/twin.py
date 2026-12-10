'''twin for batch91:_exc_str.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'tools/mcp/models.py'
    PY_FN = '_exc_str'
    C_FN = 'mc91_exc_str_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        from tools.mcp.models import _exc_str as _f
        class _FxExc(Exception):
            def __str__(self):
                return fx.get('msg') or ''
            def __repr__(self):
                return fx.get('repr_str') or ''
        return _f(_FxExc())

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
