"""twin for agent/learning_graph_render.py:_hsl_to_rgb (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "agent/learning_graph_render.py"
    PY_FN = "_hsl_to_rgb"
    C_FN = "_hsl_to_rgb"

    # The harness holds s/l at 0.55/0.5 and varies the hue; the shared walker would
    # hand the fn one string, which is a TypeError for a 3-arg pure function.
    def call(self, inp, inputs, idx=0):
        return self._fn(float(inp), 0.55, 0.5)

    def norm(self, c, result):
        # C returns "r,g,b"; Python returns a tuple, whose str() is "(r, g, b)".
        # The port's rendering is the contract, not the language's repr.
        c.valstr("%d,%d,%d" % tuple(result))


_t = _Twin()
trace = _t.trace
run = _t.run
