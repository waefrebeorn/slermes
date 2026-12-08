"""twin: _import_db_member."""
import json as _j, sqlite3, tempfile, zipfile
from pathlib import Path as _Path
from watercup_twin_runtime import TwinBase
def _mkdb(p, ns, nm):
    conn = sqlite3.connect(str(p))
    conn.execute("CREATE TABLE sessions(id INTEGER)")
    conn.execute("CREATE TABLE messages(id INTEGER)")
    conn.executemany("INSERT INTO sessions VALUES(1)", [()] * ns)
    conn.executemany("INSERT INTO messages VALUES(1)", [()] * nm)
    conn.commit(); conn.close()
def _counts(p):
    try:
        conn = sqlite3.connect(str(p))
        s = conn.execute("SELECT COUNT(*) FROM sessions").fetchone()[0]
        m = conn.execute("SELECT COUNT(*) FROM messages").fetchone()[0]
        conn.close()
        return "%s,%s" % (s, m)
    except Exception:
        return "null"
def _count_rows(p):
    try:
        conn = sqlite3.connect(str(p))
        s = conn.execute("SELECT COUNT(*) FROM sessions").fetchone()[0]
        m = conn.execute("SELECT COUNT(*) FROM messages").fetchone()[0]
        conn.close()
        return (s, m)
    except Exception:
        return None
class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/backup_restore.py"; PY_FN = "_import_db_member"
    C_FN = "import_db_member"
    def call(self, inp, inputs, idx=0):
        d = _j.loads(inp)
        td = _Path(tempfile.mkdtemp())
        srcdb = td / "member_src.db"
        _mkdb(srcdb, int(d.get("src_sessions", 0)), int(d.get("src_messages", 0)))
        zp = td / "a.zip"
        with zipfile.ZipFile(zp, "w", compression=zipfile.ZIP_STORED) as zf: zf.writestr("state.db", srcdb.read_bytes())
        target = td / "state.db"
        if d.get("target_exists", True): _mkdb(target, int(d.get("target_sessions", 0)), int(d.get("target_messages", 0)))
        counter = (lambda p: _count_rows(p)) if d.get("count") else None
        if d.get("lock"):
            import msvcrt
            lf = open(str(td / "gateway.lock"), "w+b")
            lf.write(b" "); lf.flush()
            lf.seek(0)
            msvcrt.locking(lf.fileno(), msvcrt.LK_NBLCK, 1)
            try:
                with zipfile.ZipFile(zp) as zf: result = self._fn(zf, "state.db", target, d.get("new_file_mode"), counter)
            finally:
                msvcrt.locking(lf.fileno(), msvcrt.LK_UNLCK, 1); lf.close()
        else:
            with zipfile.ZipFile(zp) as zf: result = self._fn(zf, "state.db", target, d.get("new_file_mode"), counter)
        rr = "null" if result is None else "%s,%s" % (result[0], result[1])
        return [rr, _counts(target)]
    def norm(self, c, result):
        c.valstr(_j.dumps(result, separators=(",", ":"), ensure_ascii=False))
_t = _Twin(); trace = _t.trace; run = _t.run
