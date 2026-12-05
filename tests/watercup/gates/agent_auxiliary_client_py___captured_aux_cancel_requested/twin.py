"""Twin for agent/auxiliary_client.py:_captured_aux_cancel_requested.

The reference calls the cancellation source and bool()s the answer, swallowing any exception. The port
takes that answer already evaluated, so the fixture is the VALUE; the callable is built here.
"""
import base64
import os
import re

from watercup_twin_runtime import TwinBase

SRC = os.path.join(os.environ.get("HERMES_PY", r"C:\Users\eman5\hermes-agent"),
                   "agent", "auxiliary_client.py")
_NS = None


def _load():
    text = open(SRC, encoding="utf-8", errors="replace").read()
    # The body logs through `logger`; a stub keeps the function executable without importing the module.
    class _Log:
        def debug(self, *a, **k):
            pass

    ns = {"logger": _Log()}
    m = re.search(r"^def _captured_aux_cancel_requested\(.*?(?=^def |^class |\Z)", text, re.S | re.M)
    if m:
        exec(compile(m.group(0), SRC, "exec"), ns)
    return ns


class _Twin(TwinBase):
    PY_MODULE = "agent/auxiliary_client.py"
    PY_FN = "_captured_aux_cancel_requested"

    def call(self, inp, inputs, idx=0):
        global _NS
        if _NS is None:
            _NS = _load()
        fn = _NS.get("_captured_aux_cancel_requested")
        if fn is None:
            raise RuntimeError("reference function not found in source")
        value = int(base64.b64decode(inputs[idx]).decode("utf-8", "replace"))
        return fn(lambda: value)


_t = _Twin()
trace = _t.trace
run = _t.run
