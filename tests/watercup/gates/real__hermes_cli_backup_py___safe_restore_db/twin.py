"""twin: _safe_restore_db."""
import json as _j, os, sqlite3, tempfile
from pathlib import Path as _Path
from watercup_twin_runtime import TwinBase
def _mkdb(p, ns, nm, ep):
    conn = sqlite3.connect(str(p))
    conn.execute("CREATE TABLE sessions(id INTEGER)")
    conn.execute("CREATE TABLE messages(id INTEGER)")
    conn.executemany("INSERT INTO sessions VALUES(1)", [()] * ns)
    conn.executemany("INSERT INTO messages VALUES(1)", [()] * nm)
    if ep:
        conn.execute("CREATE TABLE runtime_epoch(singleton INTEGER PRIMARY KEY CHECK(singleton=1), epoch INTEGER NOT NULL CHECK(epoch>0), instance_id TEXT NOT NULL)")
        conn.execute("INSERT INTO runtime_epoch VALUES(1,?, 'test') ON CONFLICT(singleton) DO UPDATE SET epoch=excluded.epoch", (ep,))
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
def _epoch(p):
    try:
        conn = sqlite3.connect(str(p))
        r = conn.execute("SELECT epoch FROM runtime_epoch WHERE singleton=1").fetchone()
        conn.close()
        return str(r[0]) if r else "null"
    except Exception:
        return "null"
class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/backup_restore.py"; PY_FN = "_safe_restore_db"
    C_FN = "safe_restore_db"
    def call(self, inp, inputs, idx=0):
        d = _j.loads(inp)
        td = _Path(tempfile.mkdtemp())
        src = td / "src.db"
        dst = td / d.get("dst_name", "copy.db")
        if d.get("src_kind", "valid") == "valid": _mkdb(src, int(d.get("src_sessions", 0)), int(d.get("src_messages", 0)), int(d.get("src_epoch", 0) or 0))
        elif d.get("src_kind") == "garbage": src.write_bytes(b"not a sqlite database file at all, definitely garbage bytes........")
        _mkdb(dst, int(d.get("dst_sessions", 0)), int(d.get("dst_messages", 0)), int(d.get("dst_epoch", 0) or 0))
        if d.get("lock"):
            import msvcrt
            lf = open(str(td / "gateway.lock"), "w+b")
            lf.write(b" "); lf.flush()
            lf.seek(0)
            msvcrt.locking(lf.fileno(), msvcrt.LK_NBLCK, 1)
            try:
                ok = self._fn(src, dst)
            finally:
                msvcrt.locking(lf.fileno(), msvcrt.LK_UNLCK, 1); lf.close()
        else:
            ok = self._fn(src, dst)
        return [bool(ok), _counts(dst), _epoch(dst)]
    def norm(self, c, result):
        c.valstr(_j.dumps(result, separators=(",", ":"), ensure_ascii=False))
_t = _Twin(); trace = _t.trace; run = _t.run
