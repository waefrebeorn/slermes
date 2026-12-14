"""twin for hermes_cli/web_server_oauth.py:_external_process_cli_command -- rewired 2026-12-13; the harness was a gap sentinel."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/web_server_oauth.py"
    PY_FN = "_external_process_cli_command"
    C_FN = "external_process_cli_command"

    def norm(self, c, result):
        c.valstr("" if result is None else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
