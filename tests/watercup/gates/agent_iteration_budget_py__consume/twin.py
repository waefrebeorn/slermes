"""twin for agent/iteration_budget.py:IterationBudget.consume."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/iteration_budget.py"
    PY_FN = "IterationBudget.consume"
    C_FN = "itb_state_consume"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("agent.iteration_budget")
        st = fx.get("state") or {}
        b = mod.IterationBudget(st.get("max_total") or 0)
        b._used = st.get("used") or 0
        out = []
        for op in fx.get("ops") or []:
            if op == "consume":
                out.append("true" if b.consume() else "false")
            elif op == "refund":
                b.refund()
                out.append("void")
            else:
                out.append("skip")
        return ",".join(out) + "|%d" % b._used

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
