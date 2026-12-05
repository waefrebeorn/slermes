"""twin for tools/tool_search.py:build_catalog_listing_with_form (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "tools/tool_search_catalog.py"
    PY_FN = "build_catalog_listing_with_form"
    C_FN = "build_catalog_listing_with_form"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
