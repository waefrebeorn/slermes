"""twin for agent/skill_bundles.py:delete_bundle -- rewired 2026-12-13; the harness was a gap sentinel."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/skill_bundles.py"
    PY_FN = "delete_bundle"
    C_FN = "sbd_delete_bundle"

    def norm(self, c, result):
        c.valstr("" if result is None else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
