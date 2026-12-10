'''twin for hermes_cli/web_server.py:_cron_optional_text.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/web_server.py"
    PY_FN = "_cron_optional_text"
    C_FN = "wscr39_cron_optional_text_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        import hermes_cli.web_server_cron as _cron
        _r = _cron._cron_optional_text(fx.get("value"), strip_trailing_slash=bool(fx.get("strip_trailing_slash")))
        return "null" if _r is None else _r

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
