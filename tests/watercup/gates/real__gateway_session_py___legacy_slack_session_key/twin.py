"""twin for gateway/session_recovery.py:_legacy_slack_session_key -- rewired 2026-12-13; the harness was a gap sentinel."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "gateway/session_recovery.py"
    PY_FN = "_legacy_slack_session_key"
    C_FN = "legacy_slack_session_key"

    def norm(self, c, result):
        c.valstr("" if result is None else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
