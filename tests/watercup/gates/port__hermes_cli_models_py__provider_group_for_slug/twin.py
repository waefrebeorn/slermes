"""twin for hermes_cli/models.py:provider_group_for_slug (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/models_catalog_static.py"
    PY_FN = "provider_group_for_slug"
    C_FN = "provider_group_for_slug"

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else ("" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
