"""twin for agent/curator_backup.py:rollback."""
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
    PY_MODULE = "agent/curator_backup.py"
    PY_FN = "rollback"
    C_FN = "rollback"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            import tarfile as _tf
            import io as _io
            mod = self._mod
            d = Path(tempfile.mkdtemp(prefix="ve-rollback-"))
            skills = d / "skills"
            (skills / "skillA").mkdir(parents=True)
            (skills / "skillA" / "SKILL.md").write_text("live old", encoding="utf-8")
            (skills / "skillB").mkdir(parents=True)
            (skills / "skillB" / "SKILL.md").write_text("live b", encoding="utf-8")
            backups = skills / ".curator_backups"
            snap = backups / "2026-01-01T00-00-00Z"
            snap.mkdir(parents=True)
            data = b"restored new"
            with _tf.open(snap / "skills.tar.gz", "w:gz") as _t:
                _info = _tf.TarInfo("skillA/SKILL.md")
                _info.size = len(data)
                _t.addfile(_info, _io.BytesIO(data))
            origs = {k: mod.__dict__.get(k) for k in ("_skills_dir", "_backups_dir", "_resolve_backup", "snapshot_skills")}
            try:
                mod._skills_dir = lambda: skills
                mod._backups_dir = lambda: backups
                mod._resolve_backup = lambda backup_id=None: snap
                mod.snapshot_skills = lambda reason="", protect_ids=None: backups / "safety-snap"
                ok, msg, target = mod.rollback()
                restored = (skills / "skillA" / "SKILL.md").read_text(encoding="utf-8") if (skills / "skillA" / "SKILL.md").exists() else "-"
                return "%s:%s:%s:%s" % (ok, "restored from snapshot" in msg, restored, (skills / "skillB").exists())
            finally:
                for _k, _v in origs.items():
                    mod.__dict__[_k] = _v
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
