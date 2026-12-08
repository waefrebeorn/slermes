"""twin: _sibling_profile_homes."""
import json as _j, tempfile
from pathlib import Path as _Path
from watercup_twin_runtime import TwinBase
class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/backup.py"; PY_FN = "_sibling_profile_homes"
    C_FN = "sibling_profile_homes"
    def call(self, inp, inputs, idx=0):
        d = _j.loads(inp)
        td = _Path(tempfile.mkdtemp())
        defhome = td / "default"
        proot = defhome / "profiles"
        invok = td / "invoking"
        proot.mkdir(parents=True); invok.mkdir(parents=True)
        for nm in ["alice", "Bad_Name", "bob-2", "default", "carol_9"]: (proot / nm).mkdir(parents=True, exist_ok=True)
        (proot / "notadir.txt").write_text("x")
        import hermes_cli.profiles as _prof
        _orig_d, _orig_r = _prof._get_default_hermes_home, _prof._get_profiles_root
        _prof._get_default_hermes_home = lambda: defhome
        _prof._get_profiles_root = lambda: proot
        try:
            inv = defhome if d.get("kind") == "invoking_is_default" else invok
            homes = self._fn(inv)
        finally:
            _prof._get_default_hermes_home, _prof._get_profiles_root = _orig_d, _orig_r
        return [[name, _Path(p).relative_to(td).as_posix()] for name, p in homes]
    def norm(self, c, result):
        c.valstr(_j.dumps(result, separators=(",", ":"), ensure_ascii=False))
_t = _Twin(); trace = _t.trace; run = _t.run
