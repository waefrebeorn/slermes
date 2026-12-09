'''twin for gateway/platforms/whatsapp_common.py:WhatsAppBehaviorMixin._sanitize_outbound_text.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "gateway/platforms/whatsapp_common.py"
    PY_FN = "WhatsAppBehaviorMixin._sanitize_outbound_text"
    C_FN = "wa_sanitize_outbound_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("gateway.platforms.whatsapp_common")
        return mod.WhatsAppBehaviorMixin._sanitize_outbound_text(fx.get("content"))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
