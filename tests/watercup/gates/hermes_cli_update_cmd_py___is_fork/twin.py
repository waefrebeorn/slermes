"""Twin for hermes_cli/update_cmd_git.py:_is_fork (pure origin-URL predicate).

Loaded by SOURCE, not import: the module carries the whole git update machinery, and only the constant
and the one function are needed. Extracting the def block alone would leave OFFICIAL_REPO_URLS
undefined, so the constant assignment is exec'd too -- that is what makes the gate compare against the
real official-URL list instead of a copy.
"""
import base64
import os
import re

from watercup_twin_runtime import TwinBase

SRC = os.path.join(os.environ.get("HERMES_PY", r"C:\Users\eman5\hermes-agent"),
                   "hermes_cli", "update_cmd_git.py")
_NS = None


def _load():
    text = open(SRC, encoding="utf-8", errors="replace").read()
    ns = {}
    m = re.search(r"^OFFICIAL_REPO_URLS\s*=\s*[\{\[\(].*?^[\}\]\)]\s*$", text, re.S | re.M)
    if m:
        exec(compile(m.group(0), SRC, "exec"), ns)
    m = re.search(r"^def _is_fork\(.*?(?=^def |^class |\Z)", text, re.S | re.M)
    if m:
        exec(compile(m.group(0), SRC, "exec"), ns)
    return ns


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/update_cmd_git.py"
    PY_FN = "_is_fork"

    def call(self, inp, inputs, idx=0):
        global _NS
        if _NS is None:
            _NS = _load()
        fn = _NS.get("_is_fork")
        if fn is None:
            raise RuntimeError("reference _is_fork not found in source")
        url = base64.b64decode(inputs[idx]).decode("utf-8", "replace")
        return fn(url if url else None)


_t = _Twin()
trace = _t.trace
run = _t.run
