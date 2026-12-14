"""twin for hermes_cli/fallback_config.py:_normalized_base_url -- rewired 2026-12-13; the harness was a gap sentinel."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/fallback_config.py"
    PY_FN = "_normalized_base_url"
    C_FN = "fallback_config_normalize_base_url"

    def norm(self, c, result):
        c.valstr("" if result is None else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
