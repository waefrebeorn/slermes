'''twin for hermes_cli/telegram_managed_bot.py:is_valid_telegram_bot_token.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/telegram_managed_bot.py"
    PY_FN = "is_valid_telegram_bot_token"
    C_FN = "tmb37_is_valid_token_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.telegram_managed_bot")
        return "true" if mod.is_valid_telegram_bot_token(fx.get("token")) else "false"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
