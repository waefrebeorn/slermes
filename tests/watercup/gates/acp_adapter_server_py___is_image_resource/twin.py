"""twin for acp_adapter/server.py:_is_image_resource (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "acp_adapter/content.py"
    PY_FN = "_is_image_resource"
    C_FN = "acps_is_image_resource"

    def norm(self, c, result):
        c.valstr(str(int(result)) if isinstance(result, (int, bool)) and not isinstance(result, str) else ("0" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
