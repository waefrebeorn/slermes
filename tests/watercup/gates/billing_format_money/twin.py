"""twin for agent/billing_view.py:format_money.

The harness takes the fixture as a string, converts it with atof() and passes the double; the twin must
convert the same way (the reference takes a Decimal, not a str), or every fixture raises and the gate
compares one error cup against eight real answers. "NULL" is the corpus sentinel for None, which the
reference renders as an em dash.
"""
import json as _j
from decimal import Decimal, InvalidOperation

from watercup_twin_runtime import TwinBase


def _parse(inp):
    """The fixture as the harness sees it: a JSON value when it parses, else the raw string."""
    if not isinstance(inp, str):
        return inp
    try:
        return _j.loads(inp)
    except Exception:
        return inp


class _Twin(TwinBase):
    PY_MODULE = "agent/billing_view.py"
    PY_FN = "format_money"
    C_FN = "format_money"

    def call(self, inp, inputs, idx=0):
        raw = _parse(inp)
        if raw is None or (isinstance(raw, str) and raw.strip().upper() == "NULL"):
            return self._fn(None)
        text = str(raw).strip()
        try:
            # Convert the way the harness does -- through a double. Decimal("0.005") is exactly 0.005
            # and quantizes to 0.00, while atof("0.005") is 0.005000000000000000104 and formats to
            # 0.01; a twin that keeps the exact decimal reports a rounding "bug" that is really the
            # input conversion disagreeing.
            amount = Decimal(float(text))
        except (InvalidOperation, ValueError):
            amount = Decimal(0)      # atof() semantics: an unparseable fixture is 0.0
        return self._fn(amount)

    def norm(self, c, result):
        c.valstr(str(result))


class _TwinBranch(_Twin):
    """Sets _branch BEFORE each cup is built.

    TwinBase.trace folds getattr(self, "_branch", None) into the cup and only then calls self.call, so a
    branch decided inside call() lands one fixture late. The harness folds whether the value is whole
    dollars; this computes the same condition per fixture up front.
    """

    def _branch_for(self, inp):
        raw = _parse(inp)
        if raw is None or (isinstance(raw, str) and raw.strip().upper() == "NULL"):
            return None
        text = str(raw).strip()
        try:
            amount = Decimal(float(text))
        except (InvalidOperation, ValueError):
            amount = Decimal(0)
        return 1 if amount == amount.to_integral_value() else 0

    def run(self, inputs):
        out = []
        for i, inp in enumerate(inputs):
            _t._branch = self._branch_for(inp)
            out.append(self.trace(inp, inputs, i))
        return out


_t = _TwinBranch()
trace = _t.trace
run = _t.run
