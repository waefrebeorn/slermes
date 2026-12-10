'''twin for hermes_cli/web_server.py:_platform_env_prefixes.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/web_server.py"
    PY_FN = "_platform_env_prefixes"
    C_FN = "wsh39_platform_env_prefixes_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        import hermes_cli.web_server_messaging as _msg
        import hermes_cli.profile_channels as _pc
        _orig = getattr(_pc, "platform_env_prefixes", None)
        if _orig is not None:
            _pc.platform_env_prefixes = lambda pid: tuple(fx.get("prefixes") or [])
        try:
            return ",".join(_msg._platform_env_prefixes(fx.get("platform_id") or ""))
        finally:
            if _orig is not None:
                _pc.platform_env_prefixes = _orig

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
