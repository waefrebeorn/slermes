"""twin for agent/learning_graph_render.py:hex_to_rgb (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "agent/learning_graph_render.py"
    PY_FN = "hex_to_rgb"
    C_FN = "hex_to_rgb"

    def norm(self, c, result):
        # The C port renders "r,g,b"; str((255, 0, 0)) is "(255, 0, 0)" and every cup
        # mismatched on punctuation alone.
        if isinstance(result, (tuple, list)):
            c.valstr(",".join(str(int(x)) for x in result))
        else:
            c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
