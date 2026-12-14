"""twin for agent/transports/codex.py:_rename_client_web_search_for_xai -- rewired 2026-12-13; the harness was a gap sentinel."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/transports/codex.py"
    PY_FN = "_rename_client_web_search_for_xai"
    C_FN = "codex_rename_client_web_search_for_xai"

    def norm(self, c, result):
        c.valstr("" if result is None else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
