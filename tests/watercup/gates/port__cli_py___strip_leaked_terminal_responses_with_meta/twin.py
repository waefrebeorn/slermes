"""twin for cli.py:_strip_leaked_terminal_responses_with_meta (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/cli_terminal_input.py"
    PY_FN = "_strip_leaked_terminal_responses_with_meta"
    C_FN = "_strip_leaked_terminal_responses_with_meta"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
