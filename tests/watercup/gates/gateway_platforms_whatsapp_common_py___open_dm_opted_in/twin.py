"""twin for gateway/platforms/whatsapp_common.py:_open_dm_opted_in (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "gateway/platforms/access_policy_mixin.py"
    PY_FN = "_open_dm_opted_in"
    C_FN = "gateway_dm_opted_in"

    def norm(self, c, result):
        c.valstr("true" if result else "false")


    def call(self, inp, inputs, idx=0):
        # LIVE takes no arguments; the generated fixture string made it raise TypeError and
        # the gate read that as a defect in the function.
        return self._fn()


_t = _Twin()
trace = _t.trace
run = _t.run
