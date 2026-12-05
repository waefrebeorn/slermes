"""Twin for _has_upstream_remote: builds the SAME repo state independently, then asks the reference.

The reference shells out to git (`_git_ok(git_cmd, ["remote","get-url","upstream"], cwd)`), so the
helpers it needs are exec'd from source along with the function; nothing is imported.
"""
import base64
import contextlib
import os
import re
import shlex
import shutil
import subprocess
import sys
import typing
from pathlib import Path
from typing import Optional, List

from watercup_twin_runtime import TwinBase

SRC = os.path.join(os.environ.get("HERMES_PY", r"C:\Users\eman5\hermes-agent"),
                   "hermes_cli", "update_cmd_git.py")
WANTED = ("_git_stdout", "_git_run", "_git_ok", "_has_upstream_remote")
_NS = None


def _load():
    text = open(SRC, encoding="utf-8", errors="replace").read()
    ns = {"os": os, "subprocess": subprocess, "re": re, "shlex": shlex, "sys": sys,
          "suppress": contextlib.suppress, "Path": Path, "Optional": Optional, "List": List}
    for name in WANTED:
        m = re.search(r"^def " + name + r"\(.*?(?=^def |^class |\Z)", text, re.S | re.M)
        if m:
            exec(compile(m.group(0), SRC, "exec"), ns)
    return ns


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/update_cmd_git.py"
    PY_FN = "_has_upstream_remote"

    def call(self, inp, inputs, idx=0):
        global _NS
        if _NS is None:
            _NS = _load()
        fn = _NS.get("_has_upstream_remote")
        if fn is None:
            raise RuntimeError("reference _has_upstream_remote not found in source")
        spec = base64.b64decode(inputs[idx]).decode("utf-8", "replace")
        git = (shutil.which("git")
               or (r"C:\Program Files\Git\cmd\git.exe"
                   if os.path.exists(r"C:\Program Files\Git\cmd\git.exe") else None)
               or r"C:\Users\eman5\AppData\Local\hermes\tools\git-2.53.0-win32-x64\mingw64\bin\git.exe")
        if not git or not os.path.exists(git):
            raise RuntimeError("no git executable for the twin; the gate cannot measure a process result")
        d = os.path.join(os.getcwd(), "wc_up_py_%d" % idx)
        os.makedirs(d, exist_ok=True)
        if spec != "notrepo":
            subprocess.run([git, "-C", d, "init", "-q"], capture_output=True)
            if spec == "upstream":
                subprocess.run([git, "-C", d, "remote", "add", "upstream",
                                "https://example.invalid/up.git"], capture_output=True)
        return fn([git], Path(d))


_t = _Twin()
trace = _t.trace
run = _t.run
