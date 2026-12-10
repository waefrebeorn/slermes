'''twin for batch92:_build_utility_schemas.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'tools/mcp/schema.py'
    PY_FN = '_build_utility_schemas'
    C_FN = 'mc92_utility_schemas_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import json as _j
        _saves = []
        def _patch(name, val):
            _saves.append((name, getattr(mod, name)))
            setattr(mod, name, val)
        _patch('mcp_prefixed_tool_name', lambda s, h: (fx.get('prefixed') or {}).get(h, f"{s}_{h}"))
        try:
            _r = mod._build_utility_schemas(fx.get('server_name') or '')
            return _j.dumps(_r, sort_keys=True)
        finally:
            for _n, _v in reversed(_saves):
                setattr(mod, _n, _v)

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
