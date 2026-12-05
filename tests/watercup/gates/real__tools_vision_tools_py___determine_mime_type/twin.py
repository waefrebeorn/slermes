"""twin for tools/vision_tools.py:_determine_mime_type (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "tools/vision_tools_image_prep.py"
    PY_FN = "_determine_mime_type"
    C_FN = "_determine_mime_type"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
