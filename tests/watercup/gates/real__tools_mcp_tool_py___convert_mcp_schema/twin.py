'''twin for batch92:_convert_mcp_schema.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'tools/mcp/schema.py'
    PY_FN = '_convert_mcp_schema'
    C_FN = 'mc92_convert_schema_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy
        import json as _j
        from types import SimpleNamespace as _NS
        _saves = []
        def _patch(name, val):
            _saves.append((name, getattr(mod, name)))
            setattr(mod, name, val)
        _patch('mcp_prefixed_tool_name', lambda s, n: fx.get('prefixed_name'))
        _patch('strip_tool_metadata_text', lambda s: s)
        _patch('strip_schema_annotations', lambda schema, name: schema)
        _patch('_normalize_mcp_input_schema', lambda schema: schema)
        _patch('mcp_field', lambda tool, a, b: fx.get('schema_alt') if fx.get('use_alt') else fx.get('schema'))
        try:
            _tool = _NS(name=fx.get('tool_name'), description=fx.get('description'))
            _r = mod._convert_mcp_schema(fx.get('server_name') or '', _tool)
            return _j.dumps(_r, sort_keys=True)
        finally:
            for _n, _v in reversed(_saves):
                setattr(mod, _n, _v)

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
