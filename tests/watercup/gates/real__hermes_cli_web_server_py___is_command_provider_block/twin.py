"""twin for hermes_cli/web_server.py:_is_command_provider_block (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/web_server_config.py"
    PY_FN = "_is_command_provider_block"
    C_FN = "_is_command_provider_block"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
