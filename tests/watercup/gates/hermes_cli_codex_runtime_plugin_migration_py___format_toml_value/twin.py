'''twin for hermes_cli/codex_runtime_plugin_migration.py:_format_toml_value.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/codex_runtime_plugin_migration.py"
    PY_FN = "_format_toml_value"
    C_FN = "crt_format_toml_value_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.codex_runtime_plugin_migration")
        try:
            return mod._format_toml_value(fx.get("v"))
        except ValueError:
            return "exc:ValueError"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
