"""twin for agent/i18n.py::t with an explicit lang.

OBSERVABLE = the translated string for t(key, lang="en"). The old twin had to mirror a hand-written C branch
ladder (B1..B4) instead of the reference's behaviour, so every fixture mismatched structurally.
"""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/i18n.py"
    PY_FN = "t"
    C_FN = "i18n_t_lang"

    def call(self, inp, inputs, idx=0):
        key = "" if inp in (None, "NULL") else str(inp)
        return self._fn(key, lang="en")

    def norm(self, c, result):
        c.valstr("" if result is None else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
