"""twin for hermes_cli/web_server_boundary.py:_host_header_hostname -- rewired 2026-12-13; the harness was a gap sentinel."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/web_server_boundary.py"
    PY_FN = "_host_header_hostname"
    C_FN = "w18_webserver_e8a789_host_header_hostname"

    def norm(self, c, result):
        c.valstr("" if result is None else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
