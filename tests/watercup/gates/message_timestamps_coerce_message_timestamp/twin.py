"""twin for gateway/message_timestamps.py:coerce_message_timestamp.

Three things had to match the harness, none of which are the function's answer:
- a None answer is the harness's "none" string, not int(None) (which raised and produced one error cup
  for every fixture);
- the harness renders the value as Python's float repr ("1700000000.0"), so the twin must use repr of a
  float, not int();
- the harness folds its primary branch (is the input blank after stripping), and TwinBase.trace folds
  _branch BEFORE calling call(), so the value has to be set per fixture in run().
"""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "gateway/message_timestamps.py"
    PY_FN = "coerce_message_timestamp"
    C_FN = "mts_coerce_message_timestamp"
    # The harness writes "none" for a None answer; TwinBase folds "" for None unless this is set, and
    # norm() is then never called -- which is why every "cannot parse" fixture differed.
    NORM_NONE = True

    def norm(self, c, result):
        if result is None:
            c.valstr("none")
            return
        c.valstr(repr(float(result)))

    def _blank(self, inp):
        return str(inp or "").strip() == ""

    def run(self, inputs):
        out = []
        for i, inp in enumerate(inputs):
            self._branch = self._blank(inp)
            out.append(self.trace(inp, inputs, i))
        return out


_t = _Twin()
trace = _t.trace
run = _t.run
