"""twin for hermes_cli/profiles.py:_should_redact_export_file (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/profiles_export_scrub.py"
    PY_FN = "_should_redact_export_file"
    C_FN = "profiles_should_redact_export_file"

    def norm(self, c, result):
        c.valstr(str(int(result)) if isinstance(result, (int, bool)) and not isinstance(result, str) else ("0" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
