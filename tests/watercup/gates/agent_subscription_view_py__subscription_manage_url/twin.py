"""twin for agent/subscription_view.py:subscription_manage_url."""
from watercup_twin_runtime import TwinBase

def _state(mod, fx):
    st = fx.get("state") or {}
    def tier(t):
        o = mod.SubscriptionTier.__new__(mod.SubscriptionTier)
        sa = object.__setattr__
        sa(o, "tier_id", t.get("tier_id"))
        sa(o, "name", t.get("name") or "")
        sa(o, "tier_order", t.get("tier_order") or 0)
        sa(o, "dollars_per_month", t.get("dollars_per_month"))
        sa(o, "monthly_credits", t.get("monthly_credits"))
        sa(o, "is_current", bool(t.get("is_current")))
        sa(o, "is_enabled", t.get("is_enabled", True))
        return o
    obj = mod.SubscriptionState.__new__(mod.SubscriptionState)
    sa = object.__setattr__
    cur = st.get("current")
    if cur is not None:
        c = mod.CurrentSubscription.__new__(mod.CurrentSubscription)
        sa(c, "tier_id", cur.get("tier_id"))
        sa(obj, "current", c)
    else:
        sa(obj, "current", None)
    sa(obj, "tiers", tuple(tier(t) for t in st.get("tiers") or ()))
    sa(obj, "portal_url", st.get("portal_url") or fx.get("portal_url"))
    sa(obj, "org_id", st.get("org_id") or fx.get("org_id"))
    return obj


class _Twin(TwinBase):
    PY_MODULE = "agent/subscription_view.py"
    PY_FN = "subscription_manage_url"
    C_FN = "sv_manage_url_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("agent.subscription_view")
        r = mod.subscription_manage_url(_state(mod, fx), fx.get("tier_id"))
        return r if r is not None else "null"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
