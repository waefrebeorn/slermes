'''twin for hermes_cli/web_server.py:_field_is_set.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/web_server.py"
    PY_FN = "_field_is_set"
    C_FN = "wscfg39_field_is_set_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        import hermes_cli.web_server_memory as _mem
        _o1 = getattr(_mem, "_env_lookup", None)
        _o2 = getattr(_mem, "_field_value", None)
        if _o1 is not None: _mem._env_lookup = lambda k: fx.get("env_val")
        if _o2 is not None: _mem._field_value = lambda f, d: fx.get("field_value")
        try:
            return "true" if _mem._field_is_set(fx.get("field") or {}, fx.get("data") or {}) else "false"
        finally:
            if _o1 is not None: _mem._env_lookup = _o1
            if _o2 is not None: _mem._field_value = _o2

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
