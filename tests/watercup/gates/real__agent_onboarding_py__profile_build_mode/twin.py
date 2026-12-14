"""twin for agent/onboarding.py:profile_build_mode -- rewired 2026-12-13; the harness was a gap sentinel."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/onboarding.py"
    PY_FN = "profile_build_mode"
    C_FN = "obd_profile_build_mode"

    def call(self, inp, inputs, idx=0):
        # The reference takes a Mapping; passing the fixture TEXT made every config answer "ask" because a
        # str has no onboarding section. Parse it the way the harness does.
        raw = inp
        if isinstance(raw, str):
            try:
                import json as _j
                raw = _j.loads(raw)
            except Exception:
                raw = inp
        return self._fn(raw)

    def norm(self, c, result):
        c.valstr("" if result is None else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
