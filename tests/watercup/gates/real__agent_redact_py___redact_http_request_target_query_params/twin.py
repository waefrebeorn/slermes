"""twin for agent/redact.py:_redact_http_request_target_query_params -- rewired 2026-12-13; the harness was a gap sentinel."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/redact.py"
    PY_FN = "_redact_http_request_target_query_params"
    C_FN = "red_redact_http_request_target_query_params"

    def norm(self, c, result):
        c.valstr("" if result is None else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
