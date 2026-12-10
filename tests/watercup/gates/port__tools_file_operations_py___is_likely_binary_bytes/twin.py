'''twin for tools/file_operations.py:_is_likely_binary_bytes.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "tools/file_operations.py"
    PY_FN = "_is_likely_binary_bytes"
    C_FN = "fo43_is_likely_binary_bytes_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        import tools.file_operations as _fo
        _cls = getattr(_fo, "ShellFileOperations", None) or getattr(_fo, "FileOperations", None)
        _f = getattr(_cls, "_is_likely_binary_bytes") if _cls else getattr(_fo, "_is_likely_binary_bytes")
        return "true" if _f(bytes.fromhex(fx.get("hex") or "")) else "false"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
