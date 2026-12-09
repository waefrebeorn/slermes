'''twin for hermes_cli/gateway_enroll.py:_resolve_connector_url.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/gateway_enroll.py"
    PY_FN = "_resolve_connector_url"
    C_FN = "ge_resolve_connector_url_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        import os as _os
        mod = _sys.modules.get("hermes_cli.gateway_enroll")
        had = "GATEWAY_RELAY_URL" in _os.environ
        old = _os.environ.get("GATEWAY_RELAY_URL")
        if fx.get("env_url") is None:
            _os.environ.pop("GATEWAY_RELAY_URL", None)
        else:
            _os.environ["GATEWAY_RELAY_URL"] = fx["env_url"]
        import importlib as _il
        runmod = None
        orig_load = None
        try:
            runmod = _il.import_module("gateway.run")
            orig_load = getattr(runmod, "_load_gateway_config", None)
        except Exception:
            runmod = None
        if runmod is not None:
            if fx.get("config_raises"):
                def _boom():
                    raise RuntimeError("no config")
                runmod._load_gateway_config = _boom
            elif orig_load is not None:
                runmod._load_gateway_config = lambda: {"gateway": {"relay_url": fx.get("config_url") or ""}}
        try:
            r = mod._resolve_connector_url(fx.get("override"))
            return "null" if r is None else r
        finally:
            if had:
                _os.environ["GATEWAY_RELAY_URL"] = old
            else:
                _os.environ.pop("GATEWAY_RELAY_URL", None)
            if runmod is not None and orig_load is not None:
                runmod._load_gateway_config = orig_load

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
