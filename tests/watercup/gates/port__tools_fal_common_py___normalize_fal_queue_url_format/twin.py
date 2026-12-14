"""twin for tools/fal_common.py:_normalize_fal_queue_url_format -- rewired 2026-12-13; the harness was a gap sentinel."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "tools/fal_common.py"
    PY_FN = "_normalize_fal_queue_url_format"
    C_FN = "cli_tools_fal_common__normalize_fal_queue_url_format"

    def norm(self, c, result):
        c.valstr("" if result is None else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
