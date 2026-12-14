"""twin for hermes_cli/model_normalize.py:_strip_vendor_prefix -- rewired 2026-12-13; the harness was a gap sentinel."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/model_normalize.py"
    PY_FN = "_strip_vendor_prefix"
    C_FN = "hcli_strip_vendor_prefix"

    def norm(self, c, result):
        c.valstr("" if result is None else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
