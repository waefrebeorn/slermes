'''twin for hermes_cli/config.py:_quote_env_value.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/config.py"
    PY_FN = "_quote_env_value"
    C_FN = "cfg25_quote_env_value_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.config")
        return mod._quote_env_value(bytes.fromhex(fx["value_hex"]).decode("utf-8") if "value_hex" in fx else (fx.get("value") or ""))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
