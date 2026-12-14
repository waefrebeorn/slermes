"""twin for hermes_cli/config_providers.py:_canonical_api_mode (thin: shared runtime)."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/config_providers.py"
    PY_FN = "_canonical_api_mode"
    C_FN = "canonical_api_mode"

    def norm(self, c, result):
        c.valstr("" if result is None else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
