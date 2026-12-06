"""twin for hermes_cli/config.py:edit_config.

Decision only: subprocess.run is captured, never executed (launching $EDITOR is what hung the batch at rc=124).
stdout is captured because "Created ...", "Opening ... in ..." and "No editor found ..." are the user contract.
The twin's own temp home is rewritten to "<HOME>", matching the harness, so the cup compares path SHAPE.
"""
import io
import json
import os
import tempfile
from contextlib import redirect_stdout, redirect_stderr

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/config.py"
    PY_FN = "edit_config"
    NORM_NONE = True

    def call(self, inp, inputs, idx=0):
        home = tempfile.mkdtemp(prefix="wc_ec_py_")
        self._mod.os.environ["HERMES_HOME"] = home
        calls = []
        real_run = self._mod.subprocess.run
        self._mod.subprocess.run = lambda *a, **k: calls.append(a[0] if a else k.get("args"))
        buf = io.StringIO()
        try:
            with redirect_stdout(buf), redirect_stderr(buf):
                self._fn()
        except SystemExit as e:
            return ("exit", e.code, buf.getvalue(), home)
        finally:
            self._mod.subprocess.run = real_run
        return ("ok", calls, buf.getvalue(), home)

    def norm(self, c, result):
        if not isinstance(result, tuple):
            c.valstr("st=?")
            return
        kind, payload, out, home = result
        if kind == "exit":
            c.valstr("exit=%s" % payload)
            return
        st, editor, path = 3, "", ""
        for ln in out.splitlines():
            if ln.startswith("Opening ") and " in " in ln:
                rest = ln[len("Opening "):]
                path, _, editor = rest.rpartition(" in ")
                editor = editor.rstrip(".")
                st = 4
        created = 1 if any(l.startswith("Created ") for l in out.splitlines()) else 0
        home_fwd = home.replace("\\", "/")
        path = path.replace("\\", "/")
        if path.startswith(home_fwd):
            path = "<HOME>" + path[len(home_fwd):]
        _s = "st=%d;created=%d;editor=%s;path=%s" % (st, created, editor, path)
        c.valstr(_s)


_t = _Twin()
trace = _t.trace
run = _t.run
