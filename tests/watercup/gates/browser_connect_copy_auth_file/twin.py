"""twin for hermes_cli/browser_connect.py:_copy_auth_file.

(src_file, dst_file, *, deadline_s=None) -> reason | None. The twin builds the same source tree as
the harness, calls the LIVE function and reports the same (ok, dst_exists, rows) summary -- never the
raw message, which embeds absolute paths.
"""
import json
import os
import sqlite3

from watercup_twin_runtime import TwinBase

BASE = os.path.join(os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))),
                    "build", "home_watercup")
FIX = os.path.join(os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))),
                   "build", "home_watercup")


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/browser_connect.py"
    PY_FN = "_copy_auth_file"
    # None means SUCCESS here, and TwinBase renders None as "" unless this is set -- which made the
    # success case look identical to a blind twin on every fixture.
    NORM_NONE = True

    def call(self, inp, inputs, idx=0):
        obj = json.loads(inp)
        cse = obj.get("case", "x")
        name = obj.get("name", "Preferences")
        rows = int(obj.get("rows") or 0)
        root = os.path.join(BASE, "auth_" + cse + "_py")
        src = os.path.join(root, "src", name)
        dst = os.path.join(root, "dst", name)
        os.makedirs(os.path.dirname(src), exist_ok=True)
        for p in (src, dst):
            if os.path.exists(p):
                os.remove(p)
        if rows > 0:
            db = sqlite3.connect(src)
            db.execute("CREATE TABLE t(v INTEGER)")
            db.executemany("INSERT INTO t(v) VALUES(?)", [(k,) for k in range(rows)])
            db.commit()
            db.close()
        elif name != "missing":
            with open(src, "w", encoding="utf-8") as fh:
                fh.write('{"k":1}')
        self._cse = cse
        self._rows = rows
        self._dst = dst
        return self._fn(src, dst)

    def norm(self, c, result):
        cse, rows, dst = getattr(self, "_cse", "x"), getattr(self, "_rows", 0), getattr(self, "_dst", "")
        if result:
            c.valstr("case=%s;ok=0;dst_exists=%d" % (cse, 0))
            return
        exists = 1 if os.path.exists(dst) else 0
        count = -1
        if exists and rows > 0:
            try:
                db = sqlite3.connect(dst)
                count = db.execute("SELECT COUNT(*) FROM t").fetchone()[0]
                db.close()
            except Exception:
                count = -1
        elif exists:
            count = 0
        c.valstr("case=%s;ok=1;dst_exists=%d;rows=%d" % (cse, exists, count))


_t = _Twin()
trace = _t.trace
run = _t.run
