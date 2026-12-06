"""twin for cron/jobs.py:_canonical_skill_ref.

Fixtures "RAW|ROOT" (ROOT "-" = none). Patches skills_tool._skills_dir
to the sandbox root so normalize_skill_lookup_name agrees.
"""
import os
from pathlib import Path

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "cron/jobs.py"
    PY_FN = "_canonical_skill_ref"
    C_FN = "cronjobs_canonical_skill_ref_core"
    _SANDBOX = Path(__file__).resolve().parents[2] / "build" / "_cwd" / (Path(__file__).resolve().parent.name + "_twin")

    def call(self, inp, inputs, idx=0):
        raw, _, root_s = inp.rpartition("|")
        self._SANDBOX.mkdir(parents=True, exist_ok=True)
        prev = os.getcwd()
        os.chdir(self._SANDBOX)
        try:
            return self._inner(raw, root_s)
        finally:
            os.chdir(prev)

    def _inner(self, raw, root_s):
        cwd = os.getcwd()
        os.environ["USERPROFILE"] = cwd
        os.environ["HOME"] = cwd
        import agent.skill_utils as su
        import tools.skills_tool as st
        saved_sd = st._skills_dir
        saved_gsd = su.get_skills_dir
        saved_proj = su.get_project_skills_dirs
        saved_ext = su.get_external_skills_dirs
        root = None if root_s == "-" else str(Path(cwd) / root_s)
        if root is not None:
            st._skills_dir = lambda: Path(root)
            su.get_skills_dir = lambda: Path(root)
        su.get_project_skills_dirs = lambda: []
        su.get_external_skills_dirs = lambda: []
        try:
            return self._fn(raw)
        finally:
            st._skills_dir = saved_sd
            su.get_skills_dir = saved_gsd
            su.get_project_skills_dirs = saved_proj
            su.get_external_skills_dirs = saved_ext

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
