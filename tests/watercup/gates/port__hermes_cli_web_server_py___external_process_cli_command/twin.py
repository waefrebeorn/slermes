"""twin for hermes_cli/web_server.py:_external_process_cli_command (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/web_server_oauth.py"
    PY_FN = "_external_process_cli_command"
    C_FN = "_external_process_cli_command"

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else ("" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
