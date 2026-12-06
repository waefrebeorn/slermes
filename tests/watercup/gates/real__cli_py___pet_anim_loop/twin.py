"""twin for cli.py:_pet_anim_loop (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/cli_status_bar_mixin.py"
    PY_FN = "_pet_anim_loop"
    C_FN = "cli__pet_anim_loop_impl"

    def norm(self, c, result):
        c.valstr("void")


_t = _Twin()
trace = _t.trace
run = _t.run
