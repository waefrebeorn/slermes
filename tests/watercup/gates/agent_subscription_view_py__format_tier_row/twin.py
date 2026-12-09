"""twin for agent/subscription_view.py:format_tier_row."""
from decimal import Decimal as _Dec

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/subscription_view.py"
    PY_FN = "format_tier_row"
    C_FN = "sv_format_tier_row_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("agent.subscription_view")
        tf = fx.get("tier") or {}
        tier = mod.SubscriptionTier.__new__(mod.SubscriptionTier)
        object.__setattr__(tier, "name", tf.get("name") or "")
        object.__setattr__(tier, "dollars_per_month", _Dec(tf["dollars_per_month"]) if tf.get("dollars_per_month") is not None else None)
        object.__setattr__(tier, "monthly_credits", _Dec(tf["monthly_credits"]) if tf.get("monthly_credits") is not None else None)
        return mod.format_tier_row(tier)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
