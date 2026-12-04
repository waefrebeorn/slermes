"""twin for FailoverReason.is_auth -- a property on the dataclass, not a module function,
so the fixture is a reason value and the answer is membership in the two auth members."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/error_classifier.py"
    PY_FN = "is_auth"              # resolved from module globals only for reporting
    C_FN = "ec_is_auth"
    _cup_label = "cli_agent_error_classifier_is_auth"
    NORM_NONE = False

    def call(self, inp, inputs, idx=0):
        import agent.error_classifier as ec
        try:
            reason = ec.FailoverReason((inp or "").strip())
        except ValueError:
            return False
        return reason in {ec.FailoverReason.auth, ec.FailoverReason.auth_permanent}

    def norm(self, c, result):
        c.valstr("1" if result else "0")


_t = _Twin()
trace = _t.trace
run = _t.run
