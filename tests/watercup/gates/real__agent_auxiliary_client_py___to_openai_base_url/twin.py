"""twin for agent/auxiliary_openai_url.py:_to_openai_base_url -- rewired 2026-12-13; the harness was a gap sentinel."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/auxiliary_openai_url.py"
    PY_FN = "_to_openai_base_url"
    C_FN = "w13_auxiliaryo_c4a08d_to_openai_base_url"

    def norm(self, c, result):
        c.valstr("" if result is None else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
