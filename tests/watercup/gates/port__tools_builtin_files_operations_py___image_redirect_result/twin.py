"""twin for tools/builtin/files/operations.py:ShellFileOperations._image_redirect_result."""
import json as _json

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "tools/builtin/files/operations.py"
    PY_FN = "ShellFileOperations._image_redirect_result"
    C_FN = "fo51_image_redirect_result_json"

    def call(self, inp, inputs, idx=0):
        import tools.builtin.files.operations as op
        file_size = int(_json.loads(inp)["file_size"])
        return op.ShellFileOperations._image_redirect_result(file_size)

    def norm(self, c, result):
        c.valstr(
            "is_image=%d;is_binary=%d;file_size=%d;hint=%s"
            % (1 if result.is_image else 0, 1 if result.is_binary else 0,
               result.file_size, result.hint))


_t = _Twin()
trace = _t.trace
run = _t.run