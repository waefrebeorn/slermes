'''twin for agent/billing_usage.py:usage_model_from_account.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/billing_usage.py'
    PY_FN = 'usage_model_from_account'
    C_FN = 'bu49_usage_model_from_account_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        import os as _os
        fx = _json.loads(inp)
        mod = self._mod
        import types as _types
        _acc = fx.get("access")
        _sub = fx.get("subscription")
        acct = _types.SimpleNamespace(logged_in=bool(fx.get("logged_in")), paid_service_access=fx.get("paid"), paid_service_access_info=(_types.SimpleNamespace(**_acc) if isinstance(_acc, dict) else None), subscription=(_types.SimpleNamespace(**_sub) if isinstance(_sub, dict) else None))
        _g = mod.usage_model_from_account.__globals__
        _o1 = _g.get("LOW_BALANCE_THRESHOLD_USD")
        _o2 = _g.get("format_renews")
        if _o1 is not None:
            _g["LOW_BALANCE_THRESHOLD_USD"] = fx.get("threshold") or 0
        if _o2 is not None:
            _g["format_renews"] = lambda v: fx.get("renews_display") or ""
        try:
            r = mod.usage_model_from_account(acct)
        finally:
            if _o1 is not None:
                _g["LOW_BALANCE_THRESHOLD_USD"] = _o1
            if _o2 is not None:
                _g["format_renews"] = _o2
        if not r.available:
            return "false"
        def _bar(b):
            return "None" if b is None else "%s:%r/%r/spent:%r" % (b.kind, b.remaining_usd, b.total_usd, b.spent_usd)
        return "true|%s|%s|%s|%s|%r|%r|%r|%s|%s" % (r.status, r.plan_name, r.renews_at, r.renews_display, r.subscription_remaining_usd, r.topup_remaining_usd, r.total_spendable_usd, _bar(r.plan_bar), _bar(r.topup_bar))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
