'''twin for hermes_cli/nous_account.py:_subscription_from_payload.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/nous_account.py'
    PY_FN = '_subscription_from_payload'
    C_FN = 'nf67_subscription_json'
    NORM_NONE = True

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy
        _r = mod._subscription_from_payload(_copy.deepcopy(fx.get('value')))
        if _r is None:
            return None
        return {"plan": _r.plan, "tier": _r.tier, "monthly_charge": _r.monthly_charge,
                "monthly_credits": _r.monthly_credits, "current_period_end": _r.current_period_end,
                "credits_remaining": _r.credits_remaining, "rollover_credits": _r.rollover_credits}

    def norm(self, c, result):
        import json as _j
        c.valstr(_j.dumps(result, sort_keys=True))


_t = _Twin()
trace = _t.trace
run = _t.run
