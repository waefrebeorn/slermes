'''twin for hermes_cli/kanban_db_dispatch.py:configured_max_in_progress.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/kanban_db_dispatch.py"
    PY_FN = "configured_max_in_progress"
    C_FN = "kbd30_configured_max_in_progress_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        import hermes_cli.config as _cfgmod
        mod = _sys.modules.get("hermes_cli.kanban_db_dispatch")
        _orig = getattr(_cfgmod, "load_config_readonly", None)
        if fx.get("raises"):
            def _boom():
                raise RuntimeError("cfg boom")
            _cfgmod.load_config_readonly = _boom
        else:
            _cfgmod.load_config_readonly = lambda: fx.get("config")
        try:
            r = mod.configured_max_in_progress()
            return "null" if r is None else str(r)
        finally:
            if _orig is not None:
                _cfgmod.load_config_readonly = _orig

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
