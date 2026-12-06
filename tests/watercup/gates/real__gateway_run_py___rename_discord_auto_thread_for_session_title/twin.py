"""twin for gateway/run.py:_rename_discord_auto_thread_for_session_title (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "gateway/run_topics.py"
    PY_FN = "_rename_discord_auto_thread_for_session_title"
    C_FN = "grun_u_rename_discord_auto_thread_for_session_title"

    def norm(self, c, result):
        c.valstr(str(int(result)) if isinstance(result, (int, bool)) and not isinstance(result, str) else ("0" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
