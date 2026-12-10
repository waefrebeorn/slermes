'''twin for hermes_cli/web_server.py:_gateway_subcommand.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/web_server.py"
    PY_FN = "_gateway_subcommand"
    C_FN = "wsg39_gateway_subcommand_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        import hermes_cli.web_server_gateway as _gw
        import hermes_cli.web_server_profiles as _prof
        _o1 = getattr(_gw, "_own_profile_selector", None)
        _o2 = getattr(_gw, "multiplexed_profile_refusal", None)
        _o3 = getattr(_prof, "_profile_cli_args", None)
        if _o1 is not None: _gw._own_profile_selector = lambda p: fx.get("selector")
        if _o2 is not None: _gw.multiplexed_profile_refusal = lambda p, v: fx.get("refusal")
        if _o3 is not None: _prof._profile_cli_args = lambda p: list(fx.get("cli_args") or [])
        try:
            return _json.dumps(_gw._gateway_subcommand(fx.get("profile"), fx.get("verb") or ""))
        finally:
            if _o1 is not None: _gw._own_profile_selector = _o1
            if _o2 is not None: _gw.multiplexed_profile_refusal = _o2
            if _o3 is not None: _prof._profile_cli_args = _o3

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
