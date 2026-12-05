
"""Twin for a pure helper in a module the tracer refuses to import.

hermes_cli/update_cmd.py is on the untraceable list ("executes destructive live flows"). Importing it
is unsafe, but the reference for this helper is its SOURCE: exec only the def blocks it needs in a bare
namespace (os/subprocess/re), so no module-level code runs. gate.json sets twin_source_exec, which is
what tells the runner this twin never imports the module.
"""
import base64
import os
import re
import shlex
import subprocess

from watercup_twin_runtime import TwinBase

SRC = os.path.join(os.environ.get("HERMES_PY", r"C:\Users\eman5\hermes-agent"),
                   "hermes_cli", "update_cmd.py")
_NS = None
WANTED = ("_called_process_error_cmd_parts", "_called_process_error_is_python_dep_install")


def _load():
    text = open(SRC, encoding="utf-8", errors="replace").read()
    ns = {"os": os, "subprocess": subprocess, "re": re, "shlex": shlex}
    for name in WANTED:
        m = re.search(r"^def " + name + r"\(.*?(?=^def |^class |\Z)", text, re.S | re.M)
        if m:
            exec(compile(m.group(0), SRC, "exec"), ns)
    return ns




class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/update_cmd.py"
    PY_FN = "_called_process_error_is_python_dep_install"

    def call(self, inp, inputs, idx=0):
        # Loaded lazily: a module-level failure here is reported by the runner as the generic
        # "'twin' has no attribute 'run'", which hides the real cause. Keep the import side-effect free.
        global _NS
        if _NS is None:
            _NS = _load()
        fn = _NS.get(self.PY_FN)
        if fn is None:
            raise RuntimeError("reference function not found in source: " + self.PY_FN)
        argv0 = base64.b64decode(inp if idx is None else inputs[idx]).decode("utf-8", "replace")
        return fn(subprocess.CalledProcessError(returncode=1, cmd=argv0))

# The runner calls MODULE.run(inputs); TwinBase only defines the method on the instance.
_t = _Twin()
trace = _t.trace
run = _t.run
