'''twin for hermes_cli/_early_recovery.py:_should_skip_external_secret_sources.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/_early_recovery.py"
    PY_FN = "_should_skip_external_secret_sources"
    C_FN = "er_should_skip_external_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli._early_recovery")
        _orig_r = getattr(mod, "_UPDATE_RETRY_RECOVERED", None)
        if _orig_r is not None:
            mod._UPDATE_RETRY_RECOVERED = bool(fx.get("retry_recovered"))
        _orig_argv = list(_sys.argv)
        _a1 = fx.get("argv1")
        _sys.argv = ["hermes"] + ([_a1] if _a1 else []) + _orig_argv[1:]
        if _a1 is None:
            _sys.argv = _orig_argv[:1]
        try:
            return "true" if mod._should_skip_external_secret_sources() else "false"
        finally:
            if _orig_r is not None:
                mod._UPDATE_RETRY_RECOVERED = _orig_r
            _sys.argv = _orig_argv

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
