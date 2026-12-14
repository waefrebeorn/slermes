'''twin for tools/file_operations.py:normalize_read_pagination.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "tools/file_operations_common.py"
    PY_FN = "normalize_read_pagination"
    C_FN = "foc43_normalize_read_pagination_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        import tools.results as _results
        import tools.file_operations_common as _foc
        _orig = getattr(_results, "get_max_lines", None)
        if _orig is not None:
            _results.get_max_lines = lambda: fx.get("max_lines") or 0
        try:
            _o, _l = _foc.normalize_read_pagination(fx.get("offset"), fx.get("limit"))
            return "%s|%s" % (_o, _l)
        finally:
            if _orig is not None: _results.get_max_lines = _orig

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
