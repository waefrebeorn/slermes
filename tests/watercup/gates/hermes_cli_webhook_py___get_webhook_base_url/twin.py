'''twin for hermes_cli/webhook.py:_get_webhook_base_url.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/webhook.py"
    PY_FN = "_get_webhook_base_url"
    C_FN = "wh_get_base_url_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.webhook")
        orig = getattr(mod, "_get_webhook_config", None)
        if orig is not None:
            mod._get_webhook_config = lambda: (fx.get("config") or {})
        try:
            return mod._get_webhook_base_url()
        finally:
            if orig is not None:
                mod._get_webhook_config = orig

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
