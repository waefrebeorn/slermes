"""twin for hermes_cli/browser_connect.py:_last_used_profile.

Each fixture describes a synthetic browser profile tree. The twin builds its OWN copy (lstate_<case>_py)
because the runner may run the harness concurrently -- a shared tree let one side rewrite "Local State"
while the other was reading it. The fixture data is the only variable, so a difference can only come
from the logic.
"""
import json
import os

from watercup_twin_runtime import TwinBase

# Anchored to this file, not the cwd: the runner does not necessarily start in the repo root.
BASE = os.path.join(os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))),
                    "build", "home_watercup")


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/browser_connect.py"
    PY_FN = "_last_used_profile"

    def call(self, inp, inputs, idx=0):
        obj = json.loads(inp)
        cse = obj.get("case", "x")
        src = os.path.join(BASE, "lstate_" + cse + "_py")
        os.makedirs(src, exist_ok=True)
        for d in obj.get("dirs") or []:
            os.makedirs(os.path.join(src, d), exist_ok=True)
        state = os.path.join(src, "Local State")
        if os.path.exists(state):
            os.remove(state)
        if obj.get("local_state") is not None:
            with open(state, "w", encoding="utf-8") as fh:
                fh.write(obj["local_state"])
        self._case = cse
        return self._fn(src)

    def norm(self, c, result):
        c.valstr("case=%s;last=%s" % (getattr(self, "_case", "x"), result))


_t = _Twin()
trace = _t.trace
run = _t.run
