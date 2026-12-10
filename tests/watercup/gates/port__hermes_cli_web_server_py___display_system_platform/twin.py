'''twin for hermes_cli/web_server.py:_display_system_platform.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/web_server.py"
    PY_FN = "_display_system_platform"
    C_FN = "wsg39_display_system_platform_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        import hermes_cli.web_server_gateway as _gw
        _orig = getattr(_gw, "_windows_build_number", None)
        if _orig is not None:
            _gw._windows_build_number = lambda v, lbl: fx.get("build")
        try:
            _r = _gw._display_system_platform(system=fx.get("system") or "", release=fx.get("release") or "", version=fx.get("version") or "", platform_label=fx.get("platform_label") or "")
            return "%s|%s|%s|%s" % (_r["os"], _r["os_release"], _r["os_version"], _r["platform"])
        finally:
            if _orig is not None:
                _gw._windows_build_number = _orig

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
