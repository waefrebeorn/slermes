"""twin for hermes_cli/setup.py:_prompt_telegram_bot_token (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/setup_platforms.py"
    PY_FN = "_prompt_telegram_bot_token"
    C_FN = "_prompt_telegram_bot_token"

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else ("" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
