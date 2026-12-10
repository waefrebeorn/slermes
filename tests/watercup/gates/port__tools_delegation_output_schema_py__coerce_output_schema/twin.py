'''twin for tools/delegation_output_schema.py:coerce_output_schema.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/subagents/output_schema.py"
    PY_FN = "coerce_output_schema"
    C_FN = "dt42_coerce_output_schema_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        import types as _types
        import agent.subagents.output_schema as _osm
        class _FakeValidator:
            def __init__(self, schema):
                self._schema = schema
            def check_schema(self, schema):
                if fx.get("schema_error"):
                    raise ValueError(fx.get("schema_error"))
        _had_pkg = "jsonschema" in _sys.modules
        _had_val = "jsonschema.validators" in _sys.modules
        _old_pkg = _sys.modules.get("jsonschema")
        _old_val = _sys.modules.get("jsonschema.validators")
        if fx.get("jsonschema_missing"):
            _sys.modules["jsonschema"] = None
            _sys.modules["jsonschema.validators"] = None
        else:
            _pkg = _types.ModuleType("jsonschema")
            _val = _types.ModuleType("jsonschema.validators")
            _val.validator_for = lambda schema: _FakeValidator(schema)
            _pkg.validators = _val
            _sys.modules["jsonschema"] = _pkg
            _sys.modules["jsonschema.validators"] = _val
        try:
            _schema, _err = _osm.coerce_output_schema(fx.get("raw"))
            return "%s|%s" % (_json.dumps(_schema) if _schema is not None else "null", _err if _err is not None else "null")
        finally:
            if _had_pkg:
                _sys.modules["jsonschema"] = _old_pkg
            else:
                _sys.modules.pop("jsonschema", None)
            if _had_val:
                _sys.modules["jsonschema.validators"] = _old_val
            else:
                _sys.modules.pop("jsonschema.validators", None)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
