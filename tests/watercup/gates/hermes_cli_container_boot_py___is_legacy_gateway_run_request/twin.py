'''twin for hermes_cli/container_boot.py:_is_legacy_gateway_run_request.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/container_boot.py"
    PY_FN = "_is_legacy_gateway_run_request"
    C_FN = "cbt_is_legacy_gateway_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.container_boot")
        import importlib as _il
        parser = _il.import_module("hermes_cli._parser")
        orig = getattr(parser, "gateway_run_no_supervise", None)
        if orig is not None:
            parser.gateway_run_no_supervise = lambda _args: bool(fx.get("no_supervise"))
        try:
            return "true" if mod._is_legacy_gateway_run_request(fx.get("argv") or []) else "false"
        finally:
            if orig is not None:
                parser.gateway_run_no_supervise = orig

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
