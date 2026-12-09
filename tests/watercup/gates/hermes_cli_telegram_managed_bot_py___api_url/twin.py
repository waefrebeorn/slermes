'''twin for hermes_cli/telegram_managed_bot.py:_api_url.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/telegram_managed_bot.py"
    PY_FN = "_api_url"
    C_FN = "tmb_api_url_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.telegram_managed_bot")
        import os as _os
        _key = mod.TELEGRAM_ONBOARDING_URL_ENV
        _orig = _os.environ.get(_key)
        envv = fx.get("env")
        if envv is None:
            _os.environ.pop(_key, None)
        else:
            _os.environ[_key] = envv
        try:
            return mod._api_url(fx.get("api_url"))
        finally:
            if _orig is None:
                _os.environ.pop(_key, None)
            else:
                _os.environ[_key] = _orig

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
