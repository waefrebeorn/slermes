"""twin for hermes_cli/web_server.py:_gateway_subcommand (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/web_server_gateway.py"
    PY_FN = "_gateway_subcommand"
    C_FN = "gateway_subcommand_fn"

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else ("" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
