'''twin for hermes_cli/web_server.py:_resolve_restart_drain_timeout.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/web_server.py"
    PY_FN = "_resolve_restart_drain_timeout"
    C_FN = "wsl40_resolve_restart_drain_timeout_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        import hermes_cli.web_server_lifecycle as _lc
        import hermes_cli.gateway as _gw
        import gateway.restart as _gr
        _o1 = getattr(_gw, "_get_restart_drain_timeout", None)
        _o2 = getattr(_gr, "DEFAULT_GATEWAY_RESTART_DRAIN_TIMEOUT", None)
        if _o2 is not None:
            _gr.DEFAULT_GATEWAY_RESTART_DRAIN_TIMEOUT = fx.get("fallback") or 0.0
        if fx.get("import_fails"):
            def _boom():
                raise ImportError("no gateway")
            if _o1 is not None:
                _gw._get_restart_drain_timeout = _boom
            _r = _lc._resolve_restart_drain_timeout()
        else:
            if _o1 is not None:
                _gw._get_restart_drain_timeout = lambda: fx.get("primary") or 0.0
            _r = _lc._resolve_restart_drain_timeout()
        if _o1 is not None:
            _gw._get_restart_drain_timeout = _o1
        if _o2 is not None:
            _gr.DEFAULT_GATEWAY_RESTART_DRAIN_TIMEOUT = _o2
        return repr(_r)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
