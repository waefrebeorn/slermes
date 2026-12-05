"""Twin for hermes_cli/update_cmd_windows.py:_looks_like_desktop_control_plane.

Input is base64 of the raw command line (no JSON), and the answer is the reference boolean rendered as the
bare token true/false -- the same token the harness emits, so a mismatch means behaviour, not formatting.
"""
import base64
import os
import sys

from watercup_twin_runtime import TwinBase

QUARRY = os.environ.get("HERMES_PY", r"C:\Users\eman5\hermes-agent")
_NS = None


def _load():
    if QUARRY not in sys.path:
        sys.path.insert(0, QUARRY)
    from hermes_cli import update_cmd_windows as m
    return m


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/update_cmd_windows.py"
    PY_FN = "_looks_like_desktop_control_plane"
    C_FN = "looks_like_desktop_control_plane"

    def call(self, inp, inputs, idx=0):
        global _NS
        if _NS is None:
            _NS = _load()
        cmd = base64.b64decode(inputs[idx]).decode("utf-8", "replace")
        return "true" if _NS._looks_like_desktop_control_plane(cmd) else "false"


_t = _Twin()
trace = _t.trace
run = _t.run
