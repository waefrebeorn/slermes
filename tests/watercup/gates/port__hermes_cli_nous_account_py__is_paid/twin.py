'''twin for hermes_cli/nous_account.py:NousAccountState.is_paid.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/nous_account.py"
    PY_FN = "NousPortalAccountInfo.is_paid"
    C_FN = "na34_is_paid_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        import hermes_cli.nous_account as _na
        _st = object.__new__(_na.NousPortalAccountInfo)
        object.__setattr__(_st, "paid_service_access", fx.get("paid_service_access"))
        return "true" if _st.is_paid else "false"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
