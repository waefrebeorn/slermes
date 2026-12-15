"""twin for gateway/message_timestamps.py:strip_leading_message_timestamps -- rewired 2026-12-13; the harness was a gap sentinel."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "gateway/message_timestamps.py"
    PY_FN = "strip_leading_message_timestamps"
    C_FN = "mts_strip_leading_message_timestamps"

    def call(self, inp, inputs, idx=0):
        # the reference is strip_leading_message_timestamps(content, tz=None) -- TWO parameters, so the
        # generic arg-binder raised TypeError on every fixture and every Python cup was the same
        # "ERROR:TypeError".
        text = "" if inp is None else str(inp)
        return self._fn(text)

    def norm(self, c, result):
        # the reference returns (cleaned_text, embedded_epoch); the C port returns the text.
        # str(tuple) was the old observable and can never agree with a bare string.
        text = result[0] if isinstance(result, (tuple, list)) else result
        c.valstr("" if text is None else str(text))


_t = _Twin()
trace = _t.trace
run = _t.run
