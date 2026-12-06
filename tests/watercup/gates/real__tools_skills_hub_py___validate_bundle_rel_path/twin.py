"""twin for tools/skills_hub.py:_validate_bundle_rel_path (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "tools/skills_hub_models.py"
    PY_FN = "_validate_bundle_rel_path"
    C_FN = "hub_validate_bundle_rel_path"

    def norm(self, c, result):
        c.valstr("true" if result else "false")


_t = _Twin()
trace = _t.trace
run = _t.run
