"""twin for cli.py:_reload_skills (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/cli_info_mixin.py"
    PY_FN = "_reload_skills"
    C_FN = "cmd_reload_skills"

    def norm(self, c, result):
        c.valstr("void")


    def call(self, inp, inputs, idx=0):
        # LIVE takes no arguments; the generated fixture string made it raise TypeError and
        # the gate read that as a defect in the function.
        return self._fn()


_t = _Twin()
trace = _t.trace
run = _t.run
