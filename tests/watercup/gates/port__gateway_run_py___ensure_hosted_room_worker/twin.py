"""twin for gateway/run.py:_ensure_hosted_room_worker (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "gateway/run_startup.py"
    PY_FN = "_ensure_hosted_room_worker"
    C_FN = "_ensure_hosted_room_worker"

    def norm(self, c, result):
        c.valstr("void")


    def call(self, inp, inputs, idx=0):
        # LIVE takes no arguments; the generated fixture string made it raise TypeError and
        # the gate read that as a defect in the function.
        return self._fn()


_t = _Twin()
trace = _t.trace
run = _t.run
