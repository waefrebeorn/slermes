"""twin for agent/subscription_view.py:_dev_tiers (pack render)."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/subscription_view.py"
    PY_FN = "_dev_tiers"
    C_FN = "sv_dev_tiers_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("agent.subscription_view")
        tiers = mod._dev_tiers(fx.get("current_id"))
        return ";".join("%s:%s:%d:%s:%s:%s:%s" % (
            t.tier_id, t.name, t.tier_order, t.dollars_per_month, t.monthly_credits,
            "true" if t.is_current else "false", "true" if t.is_enabled else "false")
            for t in tiers)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
