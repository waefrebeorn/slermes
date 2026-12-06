"""twin for hermes_cli/main.py:_workspace_root (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "scripts/ci/catalog_validate_pinned_entries.py"
    PY_FN = "_workspace_root"
    C_FN = "_workspace_root"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
