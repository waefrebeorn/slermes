"""twin for cli.py:_resolve_attachment_path (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/cli_terminal_input.py"
    PY_FN = "_resolve_attachment_path"
    C_FN = "_resolve_attachment_path"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
