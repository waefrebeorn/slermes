"""twin: create_pre_update_snapshots_all_profiles."""
import json as _j, sqlite3, tempfile
from pathlib import Path as _Path
from watercup_twin_runtime import TwinBase
def _mkdb(p):
    conn = sqlite3.connect(str(p))
    conn.execute("CREATE TABLE sessions(id INTEGER)")
    conn.execute("CREATE TABLE messages(id INTEGER)")
    conn.execute("INSERT INTO sessions VALUES(1)")
    conn.execute("INSERT INTO messages VALUES(1)")
    conn.commit(); conn.close()
class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/backup.py"; PY_FN = "create_pre_update_snapshots_all_profiles"
    C_FN = "create_pre_update_snapshots_all_profiles"
    def call(self, inp, inputs, idx=0):
        d = _j.loads(inp)
        td = _Path(tempfile.mkdtemp())
        defhome = td / "default"
        proot = defhome / "profiles"
        invok = td / "invoking"; invok.mkdir(parents=True)
        def _layout(home, with_db):
            home.mkdir(parents=True, exist_ok=True)
            (home / "config.yaml").write_text("model: gpt-5\n", encoding="utf-8")
            if with_db:
                (home / "cron").mkdir(parents=True, exist_ok=True)
                (home / "cron" / "jobs.json").write_text(_j.dumps({"jobs": []}), encoding="utf-8")
                (home / "gateway_state.json").write_text("{}", encoding="utf-8")
                _mkdb(home / "state.db")
        _layout(defhome, True)
        _layout(proot / "alice", True)
        _layout(proot / "bob-2", False)
        if d.get("with_olds"):
            for old in ("20200101-000000", "20200102-000000"):
                op = proot / "alice" / "state-snapshots" / old / "manifest.json"
                op.parent.mkdir(parents=True, exist_ok=True)
                op.write_text("{}", encoding="utf-8")
        import hermes_cli.profiles as _prof
        _od, _or = _prof._get_default_hermes_home, _prof._get_profiles_root
        _prof._get_default_hermes_home = lambda: defhome
        _prof._get_profiles_root = lambda: proot
        try:
            results = self._fn(invoking_home=invok, keep=d.get("keep"), max_file_size=d.get("max_file_size"))
        finally:
            _prof._get_default_hermes_home, _prof._get_profiles_root = _od, _or
        snaps = {}
        counts = {}
        for pname in sorted(results):
            home = defhome if pname == "default" else proot / pname
            sroot = home / "state-snapshots"
            sdir = sroot / results[pname]
            snaps[pname] = sorted(p.relative_to(sdir).as_posix() for p in sdir.rglob("*") if p.is_file())
            counts[pname] = len([x for x in sroot.iterdir() if x.is_dir() and not x.name.startswith('.') and not x.name.endswith('.partial')])
        return {"counts": counts, "snaps": snaps}
    def norm(self, c, result):
        c.valstr(_j.dumps(result, separators=(",", ":"), ensure_ascii=False, sort_keys=True))
_t = _Twin(); trace = _t.trace; run = _t.run
