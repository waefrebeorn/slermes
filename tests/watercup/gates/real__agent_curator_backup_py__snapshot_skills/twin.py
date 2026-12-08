"""twin for agent/curator_backup.py:snapshot_skills."""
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
    PY_FN = "snapshot_skills"
    C_FN = "snapshot_skills"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            d = Path(tempfile.mkdtemp(prefix="ve-snap-"))
            skills = d / "skills"
            (skills / "skillA").mkdir(parents=True)
            (skills / "skillA" / "SKILL.md").write_text("---\nname: skillA\ndescription: A.\n---\nbody\n", encoding="utf-8")
            (skills / "skillB").mkdir(parents=True)
            (skills / "skillB" / "SKILL.md").write_text("---\nname: skillB\ndescription: B.\n---\nbody\n", encoding="utf-8")
            (skills / ".hub").mkdir(parents=True)
            (skills / ".hub" / "secret.txt").write_text("x", encoding="utf-8")
            (skills / "skillA" / ".git").mkdir(parents=True)
            (skills / "skillA" / ".git" / "config").write_text("gitconfig", encoding="utf-8")
            origs = {k: mod.__dict__.get(k) for k in ("_skills_dir", "_backups_dir", "is_enabled", "get_keep", "_backup_cron_jobs_into", "_prune_old")}
            prune_seen = []
            try:
                mod._skills_dir = lambda: skills
                mod._backups_dir = lambda: skills / ".curator_backups"
                mod.is_enabled = lambda: True
                mod.get_keep = lambda: 2
                mod._backup_cron_jobs_into = lambda dest: {"backed_up": False, "reason": "no cron/jobs.json present", "jobs_count": 0}
                def _prune(keep, protect=None):
                    prune_seen.append((keep, sorted(protect or [])))
                    return []
                mod._prune_old = _prune
                dest = mod.snapshot_skills("manual")
                import tarfile as _tf
                names = []
                if dest is not None:
                    with _tf.open(dest / "skills.tar.gz", "r:gz") as _t:
                        names = _t.getnames()
                return "%s:%s:%s:%s" % (dest is not None, "skillA/SKILL.md" in names, any(n.startswith(".hub") for n in names), prune_seen[0][0] if prune_seen else "-")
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
