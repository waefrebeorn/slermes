'''twin for hermes_cli/models.py:_ollama_probe_cache_key.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/models.py"
    PY_FN = "_ollama_probe_cache_key"
    C_FN = "ms33_ollama_probe_cache_key_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.models")
        return mod._ollama_probe_cache_key(fx.get("root") or "", fx.get("headers"))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
