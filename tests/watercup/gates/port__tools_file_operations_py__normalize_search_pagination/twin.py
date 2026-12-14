'''twin for tools/file_operations.py:normalize_search_pagination.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "tools/file_operations_common.py"
    PY_FN = "normalize_search_pagination"
    C_FN = "foc43_normalize_search_pagination_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        import tools.file_operations_common as _foc
        _o, _l = _foc.normalize_search_pagination(fx.get("offset"), fx.get("limit"))
        return "%s|%s" % (_o, _l)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
