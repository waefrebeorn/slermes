"""twin for gateway/session_context.py:set_session_vars (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "gateway/session_context.py"
    PY_FN = "set_session_vars"
    C_FN = "set_session_vars"

    def call(self, inp, inputs, idx=0):
        # Set the 7 fields the C port models (as env vars),
        # then read back via get_session_env -- the public
        # getter the env bridge uses. Projection joined by |,
        # mirroring the harness getenv read-back.
        import json as _json
        fx = _json.loads(inp)
        mod = self._mod
        mod.clear_session_vars([])
        mod.set_session_vars(
            platform=fx.get("platform") or "",
            chat_id=fx.get("chat_id") or "",
            chat_name=fx.get("chat_name") or "",
            thread_id=fx.get("thread_id") or "",
            user_id=fx.get("user_id") or "",
            user_name=fx.get("user_name") or "",
            session_key=fx.get("session_key") or "",
        )
        names = ["HERMES_SESSION_PLATFORM", "HERMES_SESSION_CHAT_ID",
                 "HERMES_SESSION_CHAT_NAME", "HERMES_SESSION_THREAD_ID",
                 "HERMES_SESSION_USER_ID", "HERMES_SESSION_USER_NAME",
                 "HERMES_SESSION_KEY"]
        return "|".join(mod.get_session_env(n) for n in names)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
