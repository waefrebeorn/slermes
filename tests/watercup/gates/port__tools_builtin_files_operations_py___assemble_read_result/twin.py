"""twin for tools/builtin/files/operations.py:ShellFileOperations._assemble_read_result."""
import json as _json

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "tools/builtin/files/operations.py"
    PY_FN = "ShellFileOperations._assemble_read_result"
    C_FN = "fo51_assemble_read_result_json"

    def call(self, inp, inputs, idx=0):
        import tools.builtin.files.operations as op
        import tools.results as res
        fx = _json.loads(inp)
        obj = object.__new__(op.ShellFileOperations)
        # The method reads the line clamp through the real getter; pin it to the
        # fixture value so the C harness's max_line_length is the same number.
        orig = res.get_max_line_length
        res.get_max_line_length = lambda: int(fx.get("max_line_length", 2000))
        try:
            return op.ShellFileOperations._assemble_read_result(
                obj, fx["read_output"],
                offset=int(fx["offset"]), end_line=int(fx["end_line"]),
                total_lines=int(fx["total_lines"]), file_size=int(fx["file_size"]),
                file_ends_with_newline=fx.get("file_ends_with_newline"))
        finally:
            res.get_max_line_length = orig

    def norm(self, c, result):
        truncated_lines = "1" if result.truncated_lines else "-"
        c.valstr(
            "total_lines=%d;file_size=%d;truncated=%d;truncated_lines=%s;hint=%s;content=%s"
            % (result.total_lines, result.file_size, 1 if result.truncated else 0,
               truncated_lines, result.hint if result.hint else "-", result.content))


_t = _Twin()
trace = _t.trace
run = _t.run