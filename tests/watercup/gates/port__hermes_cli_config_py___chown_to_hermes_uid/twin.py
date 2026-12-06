"""twin for hermes_constants._chown_to_hermes_uid (via hermes_cli/config).

Fixtures: "exists" creates dest.bin in the twin sandbox, "missing"
does not. On win32 the LIVE fn is a no-op (resolver returns
(None, None)); pack the post-call existence, mirroring the harness.
"""
import os

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/config.py"
    PY_FN = "_chown_to_hermes_uid"
    C_FN = "config_py_chown_to_hermes_uid"

    def call(self, inp, inputs, idx=0):
        target = os.path.join(os.getcwd(), "dest.bin")
        try:
            os.unlink(target)
        except OSError:
            pass
        if inp.strip() == "exists":
            with open(target, "wb") as f:
                f.write(b"x")
        self._fn("dest.bin")
        return "exists:%d" % (1 if os.path.exists(target) else 0)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
