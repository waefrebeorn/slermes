"""twin for tools/vision_tools.py:_validate_image_url -- rewired 2026-12-13; the harness was a gap sentinel."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "tools/vision_tools.py"
    PY_FN = "_validate_image_url"
    C_FN = "vision_validate_image_url"

    def norm(self, c, result):
        c.valstr("true" if result else "false")


_t = _Twin()
trace = _t.trace
run = _t.run
