'''twin for hermes_cli/telegram_managed_bot.py:_parse_owner_user_id.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/telegram_managed_bot.py"
    PY_FN = "_parse_owner_user_id"
    C_FN = "tmb_parse_owner_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.telegram_managed_bot")
        r = mod._parse_owner_user_id(fx.get("value"))
        return "null" if r is None else str(r)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
