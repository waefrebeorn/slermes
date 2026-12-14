"""twin for tools/vision_tools_image_prep.py:_rasterize_svg_to_png -- rewired 2026-12-13; the harness was a gap sentinel."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "tools/vision_tools_image_prep.py"
    PY_FN = "_rasterize_svg_to_png"
    C_FN = "vision_rasterize_svg_to_png"

    def norm(self, c, result):
        c.valstr("" if result is None else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
