"""twin for plugins/platforms/whatsapp_cloud/adapter.py:_handle_webhook -- rewired 2026-12-13; the harness was a gap sentinel."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "plugins/platforms/whatsapp_cloud/adapter.py"
    PY_FN = "_handle_webhook"
    C_FN = "wac_handle_webhook"

    def norm(self, c, result):
        c.valstr("" if result is None else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
