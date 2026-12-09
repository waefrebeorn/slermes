'''twin for hermes_cli/config.py:_is_ssh_remote_tilde_cwd.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/config.py"
    PY_FN = "_is_ssh_remote_tilde_cwd"
    C_FN = "config_is_ssh_remote_tilde_cwd"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.config")
        return "true" if mod._is_ssh_remote_tilde_cwd(fx.get("backend"), fx.get("cwd")) else "false"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
