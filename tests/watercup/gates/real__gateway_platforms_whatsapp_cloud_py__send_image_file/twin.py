"""twin for gateway/platforms/whatsapp_cloud.py:send_image_file (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "plugins/platforms/whatsapp_cloud/adapter.py"
    PY_FN = "send_image_file"
    C_FN = "send_image_file"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
