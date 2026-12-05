"""Twin for _count_commits_between: builds the same repo, asks the live reference.

The reference runs `git rev-list --count base..head` itself and does int(); the C port is a PARSER over
that stdout, so the harness hands it the real bytes. Both sides build the repo independently.
"""
import base64
import contextlib
import os
import re
import shlex
import shutil
import subprocess
import sys
import tempfile
import typing
from pathlib import Path
from typing import Optional, List

from watercup_twin_runtime import TwinBase

SRC = os.path.join(os.environ.get("HERMES_PY", r"C:\Users\eman5\hermes-agent"),
                   "hermes_cli", "update_cmd_git.py")
WANTED = ("_git_stdout", "_git_run", "_git_ok", "_count_commits_between")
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
    PY_FN = "_count_commits_between"

    def call(self, inp, inputs, idx=0):
        global _NS
        if _NS is None:
            _NS = _load()
        fn = _NS.get("_count_commits_between")
        if fn is None:
            raise RuntimeError("reference _count_commits_between not found in source")
        spec = base64.b64decode(inputs[idx]).decode("utf-8", "replace")
        n, off = (int(x) for x in spec.split())
        git = (shutil.which("git")
               or (r"C:\Program Files\Git\cmd\git.exe"
                   if os.path.exists(r"C:\Program Files\Git\cmd\git.exe") else None)
               or r"C:\Users\eman5\AppData\Local\hermes\tools\git-2.53.0-win32-x64\mingw64\bin\git.exe")
        # A directory under the build tree refused CreateProcess (WinError 5); the system temp is writable.
        d = tempfile.mkdtemp(prefix="wc_cnt_py_")
        os.makedirs(d, exist_ok=True)
        base_args = ["-c", "user.email=wc@example.invalid", "-c", "user.name=wc"]
        subprocess.run([git, "-C", d] + base_args + ["init", "-q"], capture_output=True)
        for _ in range(n):
            subprocess.run([git, "-C", d] + base_args + ["commit", "-q", "--allow-empty", "-m", "c"],
                           capture_output=True)
        return fn([git], Path(d), "HEAD~%d" % off, "HEAD")


_t = _Twin()
trace = _t.trace
run = _t.run
