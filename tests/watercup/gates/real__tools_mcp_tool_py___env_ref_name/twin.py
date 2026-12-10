'''twin for batch91:_env_ref_name.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'tools/mcp/models.py'
    PY_FN = '_env_ref_name'
    C_FN = 'mc91_env_ref_name_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        from tools.mcp.models import _env_ref_name as _f
        return _f(fx.get('ref'))

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
