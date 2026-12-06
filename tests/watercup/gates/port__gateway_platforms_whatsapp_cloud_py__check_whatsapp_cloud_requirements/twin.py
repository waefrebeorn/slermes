"""twin for gateway/platforms/whatsapp_cloud.py:check_whatsapp_cloud_requirements (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "plugins/platforms/whatsapp_cloud/adapter.py"
    PY_FN = "check_whatsapp_cloud_requirements"
    C_FN = "whatsapp_cloud_check_requirements"

    def norm(self, c, result):
        c.valstr("true" if result else "false")


    def call(self, inp, inputs, idx=0):
        # LIVE takes no arguments; the generated fixture string made it raise TypeError and
        # the gate read that as a defect in the function.
        return self._fn()


_t = _Twin()
trace = _t.trace
run = _t.run
