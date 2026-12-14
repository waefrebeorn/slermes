"""twin for tools/env_probe.py:_detect_pep668 (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "agent/environment_probe.py"
    PY_FN = "_detect_pep668"
    C_FN = "cli_tools_env_probe__detect_pep668"

    def norm(self, c, result):
        c.valstr(str(int(result)) if isinstance(result, (int, bool)) and not isinstance(result, str) else ("0" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
