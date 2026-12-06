"""twin for hermes_cli/web_server.py:_installed_hub_identifiers (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/web_server_profiles.py"
    PY_FN = "_installed_hub_identifiers"
    C_FN = "_installed_hub_identifiers"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
