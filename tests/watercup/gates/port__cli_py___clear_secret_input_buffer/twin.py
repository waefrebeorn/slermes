"""twin for cli.py:_clear_secret_input_buffer (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/cli_modal_mixin.py"
    PY_FN = "_clear_secret_input_buffer"
    C_FN = "_clear_secret_input_buffer"

    def norm(self, c, result):
        c.valstr(str(result))


    def call(self, inp, inputs, idx=0):
        # LIVE takes no arguments; the generated fixture string made it raise TypeError and
        # the gate read that as a defect in the function.
        return self._fn()


_t = _Twin()
trace = _t.trace
run = _t.run
