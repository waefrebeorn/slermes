"""twin for tools/skills_hub_search.py:_hermes_index_cache_file -- rewired 2026-12-13; the harness was a gap sentinel."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "tools/skills_hub_search.py"
    PY_FN = "_hermes_index_cache_file"
    C_FN = "skills_hub_index_cache_file"

    def norm(self, c, result):
        c.valstr("" if result is None else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
