"""twin for hermes_cli/uninstall.py:remove_node_symlinks."""
import io
import json
import logging
import os
import queue
import re
import sqlite3
import sys
import tempfile
import threading
import time
import types
from datetime import datetime, timedelta, timezone, UTC
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/uninstall.py"
    PY_FN = "remove_node_symlinks"
    C_FN = "remove_node_symlinks"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            d = Path(tempfile.mkdtemp(prefix="ve-nodesym-"))
            home = d / "home"
            node_dir = home / "node"
            node_dir.mkdir(parents=True)
            (node_dir / "node.exe").write_bytes(b"x")
            bin_dir = d / "bin"
            bin_dir.mkdir(parents=True)
            link = bin_dir / "node"
            os.symlink(node_dir / "node.exe", link)
            other = bin_dir / "npm"
            other.write_bytes(b"real")
            orig = mod._node_symlink_candidate_dirs
            try:
                mod._node_symlink_candidate_dirs = lambda: [bin_dir]
                removed = mod.remove_node_symlinks(home)
                return "%d:%s:%s" % (len(removed), link.exists() or link.is_symlink(), other.exists())
            finally:
                mod._node_symlink_candidate_dirs = orig
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
