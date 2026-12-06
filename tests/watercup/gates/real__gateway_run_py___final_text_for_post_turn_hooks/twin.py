"""twin for gateway/run.py:_final_text_for_post_turn_hooks (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "gateway/run_goals.py"
    PY_FN = "_final_text_for_post_turn_hooks"
    C_FN = "_final_text_for_post_turn_hooks"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
