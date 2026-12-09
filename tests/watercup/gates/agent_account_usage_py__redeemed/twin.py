"""twin for agent/account_usage.py:redeemed (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "agent/account_usage.py"
    PY_FN = "redeemed"
    C_FN = "agent_account_usage_redeemed"

    def call(self, inp, inputs, idx=0):
        # Constructing twin (was: shared walker handed the raw
        # string as self). redeemed is a method on
        # CodexResetRedeemResult: self.status == "reset".
        # "NULL" sentinel -> None status holder.
        import types as _types
        status = None if inp == "NULL" else inp
        cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "redeemed" in getattr(_v, "__dict__", {}):
                cls = _v
                break
        holder = _types.SimpleNamespace(status=status)
        return cls.__dict__["redeemed"].fget(holder)

    def norm(self, c, result):
        c.valstr(str(int(result)) if isinstance(result, (int, bool)) and not isinstance(result, str) else ("0" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
