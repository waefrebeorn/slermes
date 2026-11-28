"""twin for hermes_cli/nous_auth_keepalive.py:_timeout_seconds (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/nous_auth_keepalive.py"
    PY_FN = "_timeout_seconds"
    C_FN = "hermes_cli_nous_auth_keepalive_u_timeout_seconds"

    def norm(self, c, result):
        # Floats must use the runner's own canon (%.17g, wc_run.py). str(0.0) is "0.0" and str(1024.0) is
        # "1024.0", so a C printf("%.6g") that answers "0"/"1024" looked divergent on exactly the two
        # fixtures whose float repr keeps a trailing .0 -- while 1.5 and 3.14159 agreed by luck.
        if isinstance(result, float):
            c.valstr("%.17g" % result)
        elif isinstance(result, (int, bool)) and not isinstance(result, str):
            c.valstr(str(int(result)))
        else:
            c.valstr("0" if result is None else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
