"""Twin for agent/auxiliary_client.py:_affordable_max_tokens_from_error.

The function closes over THREE module-level names: the compiled regex and two integer constants. All must
be exec'd from source or the twin either NameErrors or silently compares against a copy.
"""
import base64
import json
import os
import re

from watercup_twin_runtime import TwinBase

SRC = os.path.join(os.environ.get("HERMES_PY", r"C:\Users\eman5\hermes-agent"),
                   "agent", "auxiliary_client.py")
_NS = None


def _load():
    text = open(SRC, encoding="utf-8", errors="replace").read()
    ns = {"re": re}
    for pat in (r"^_AFFORDABLE_TOKENS_RE\s*=.*$",
                r"^_AFFORDABLE_RETRY_FLOOR_TOKENS\s*=.*$",
                r"^_AFFORDABLE_RETRY_MARGIN_TOKENS\s*=.*$"):
        m = re.search(pat, text, re.M)
        if m:
            exec(compile(m.group(0), SRC, "exec"), ns)
    m = re.search(r"^def _affordable_max_tokens_from_error\(.*?(?=^def |^class |\Z)", text, re.S | re.M)
    if m:
        exec(compile(m.group(0), SRC, "exec"), ns)
    return ns


class _Twin(TwinBase):
    PY_MODULE = "agent/auxiliary_client.py"
    PY_FN = "_affordable_max_tokens_from_error"
    # The reference returns None when there is no affordable budget; the port answers JSON null. Without
    # NORM_NONE the twin would canonicalise None as the STRING "None" and every no-number fixture would.

    def call(self, inp, inputs, idx=0):
        global _NS
        if _NS is None:
            _NS = _load()
        fn = _NS.get("_affordable_max_tokens_from_error")
        if fn is None:
            raise RuntimeError("reference function not found in source")
        msg = base64.b64decode(inputs[idx]).decode("utf-8", "replace")
        got = fn(Exception(msg))
        # C answers JSON null; the twin must produce the same TOKEN, not the string "None".
        return "null" if got is None else got


_t = _Twin()
trace = _t.trace
run = _t.run
