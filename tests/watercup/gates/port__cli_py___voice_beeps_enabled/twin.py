"""twin for cli.py:_voice_beeps_enabled (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/cli_voice_mixin.py"
    PY_FN = "_voice_beeps_enabled"
    C_FN = "hcli_voice_beeps_enabled"

    def norm(self, c, result):
        c.valstr("true" if result else "false")


    def call(self, inp, inputs, idx=0):
        # LIVE takes no arguments; the generated fixture string made it raise TypeError and
        # the gate read that as a defect in the function.
        return self._fn()


_t = _Twin()
trace = _t.trace
run = _t.run
