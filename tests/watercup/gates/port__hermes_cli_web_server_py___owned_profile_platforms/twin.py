"""twin for hermes_cli/web_server_gateway.py:_owned_profile_platforms -- rewired 2026-12-13; the harness was a gap sentinel."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/web_server_gateway.py"
    PY_FN = "_owned_profile_platforms"
    C_FN = "owned_profile_platforms"

    def norm(self, c, result):
        c.valstr("" if result is None else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
