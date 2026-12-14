"""twin for tools/send_message_tool.py:_resolve_slack_user_target (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "gateway/outbound/senders.py"
    PY_FN = "_resolve_slack_user_target"
    C_FN = "tools_send_message_tool_u_resolve_slack_user_target"

    def norm(self, c, result):
        c.valstr(str(int(result)) if isinstance(result, (int, bool)) and not isinstance(result, str) else ("0" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
