"""twin for tools/builtin/files/operations.py:ShellFileOperations._write_probe_cmd."""
import json as _json

from watercup_twin_runtime import TwinBase


class _FakeShell:
    """Shell.quote's POSIX form: single quotes with '\'' escapes (see the read-probe
    twin). Path translation is not part of this builder's contract."""

    def quote(self, arg, translate_path=True):
        escaped = arg.replace("'", "'\"'\"'")
        return "'" + escaped + "'"

    def quote_native(self, arg):
        escaped = arg.replace("'", "'\"'\"'")
        return "'" + escaped + "'"


class _Twin(TwinBase):
    PY_MODULE = "tools/builtin/files/operations.py"
    PY_FN = "ShellFileOperations._write_probe_cmd"
    C_FN = "fo51_write_probe_cmd_json"

    def call(self, inp, inputs, idx=0):
        import tools.builtin.files.operations as op
        fx = _json.loads(inp)
        obj = object.__new__(op.ShellFileOperations)
        obj.shell = _FakeShell()
        return op.ShellFileOperations._write_probe_cmd(
            obj, fx["path"], fx["sentinel"], fx.get("body"))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run