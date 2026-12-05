"""twin for hermes_cli/browser_connect.py:_resolve_source_profile.

(src) -> (profile_dir_name | None, error | None). The pin comes from config in the reference, so the
twin patches _real_profile_pin with the fixture's pin -- the pin IS the input under test here.

Each side builds its OWN tree (lstate_<case>_c / _py): the runner may run the harness and the twin at
the same time, and a shared tree let one side rewrite Local State while the other read it.
"""
import json
import os

from watercup_twin_runtime import TwinBase

BASE = os.path.join(os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))),
                    "build", "home_watercup")


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/browser_connect.py"
    PY_FN = "_resolve_source_profile"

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
        pin = obj.get("pin")
        self._mod._real_profile_pin = (lambda: pin)
        self._case = cse
        self._src = src
        return self._fn(src)

    def norm(self, c, result):
        name, err = result
        name = "<none>" if name is None else str(name)
        err = "<none>" if err is None else _norm_src(str(err), getattr(self, "_case", "x"))
        c.valstr("case=%s;name=%s;err=%s" % (getattr(self, "_case", "x"), name, err))


def _norm_src(text, cse):
    """Normalise the whole quoted token that contains the case directory.

    The reference builds its message with {src!r}, and how many backslashes reach the final string
    depends on how many repr layers it passed through, so matching one exact form is a losing game.
    """
    needle = "lstate_%s_" % cse
    while True:
        i = text.find(needle)
        if i < 0:
            return text
        a = text.rfind("'", 0, i)
        b = text.find("'", i)
        if a < 0 or b < 0:
            return text
        text = text[:a] + "<SRC>" + text[b + 1:]


_t = _Twin()
trace = _t.trace
run = _t.run
