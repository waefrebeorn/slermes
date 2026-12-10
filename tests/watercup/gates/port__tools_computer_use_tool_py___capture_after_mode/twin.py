'''twin for tools/computer_use_tool.py:_capture_after_mode.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "tools/computer_use_tool.py"
    PY_FN = "_capture_after_mode"
    C_FN = "cut41_capture_after_mode_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        import hermes_cli.config as _cfg
        import tools.computer_use.tool as _cut
        _orig = getattr(_cfg, "load_config", None)
        if fx.get("raises"):
            def _boom():
                raise RuntimeError("cfg boom")
            if _orig is not None: _cfg.load_config = _boom
        else:
            if _orig is not None: _cfg.load_config = lambda: fx.get("config")
        try:
            return _cut._capture_after_mode()
        finally:
            if _orig is not None: _cfg.load_config = _orig

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
