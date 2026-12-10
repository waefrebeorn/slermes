'''twin for hermes_cli/nous_account.py:nous_policy_notice.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/nous_account.py"
    PY_FN = "nous_policy_notice"
    C_FN = "na34_policy_notice_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.nous_account")
        _orig = getattr(mod, "nous_policy_present", None)
        if _orig is not None:
            mod.nous_policy_present = lambda: fx.get("present")
        try:
            return mod.nous_policy_notice(removed=bool(fx.get("removed")))
        finally:
            if _orig is not None:
                mod.nous_policy_present = _orig

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
