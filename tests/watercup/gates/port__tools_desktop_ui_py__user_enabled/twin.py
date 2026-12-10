'''twin for tools/desktop_ui.py:user_enabled.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "tools/desktop_ui.py"
    PY_FN = "user_enabled"
    C_FN = "dui42_user_enabled_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        import hermes_cli.config as _cfg
        mod = _sys.modules.get("tools.desktop_ui")
        _orig = getattr(_cfg, "load_config_readonly", None)
        if fx.get("raises"):
            def _boom():
                raise RuntimeError("cfg boom")
            if _orig is not None: _cfg.load_config_readonly = _boom
        else:
            if _orig is not None: _cfg.load_config_readonly = lambda: fx.get("config") or {}
        try:
            return "true" if mod.user_enabled(fx.get("setting") or "", bool(fx.get("default"))) else "false"
        finally:
            if _orig is not None: _cfg.load_config_readonly = _orig

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
