"""twin for agent/billing_view.py:OrgRoleCapability.is_admin."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/billing_view.py"
    PY_FN = "is_admin"
    C_FN = "biv_is_admin"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("agent.billing_view")
        obj = mod.OrgRoleCapability.__new__(mod.OrgRoleCapability)
        obj.role = fx.get("role")
        obj.can_change_plan_raw = None
        return "true" if obj.is_admin else "false"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
