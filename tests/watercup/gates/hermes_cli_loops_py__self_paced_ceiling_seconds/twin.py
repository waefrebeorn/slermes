'''twin for hermes_cli/loops.py:self_paced_ceiling_seconds.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/loops.py"
    PY_FN = "self_paced_ceiling_seconds"
    C_FN = "lp_config_int_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.loops")
        loops_cfg = {}
        if fx.get("present"):
            loops_cfg[fx.get("key")] = fx.get("value")
        orig = getattr(mod, "_loops_config", None)
        if orig is not None:
            mod._loops_config = lambda: loops_cfg
        try:
            return str(mod.self_paced_ceiling_seconds())
        finally:
            if orig is not None:
                mod._loops_config = orig

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
