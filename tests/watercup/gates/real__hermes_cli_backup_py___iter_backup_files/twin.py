"""twin: _iter_backup_files."""
import json as _j, os, tempfile
from pathlib import Path as _Path
from watercup_twin_runtime import TwinBase
class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/backup.py"; PY_FN = "_iter_backup_files"
    C_FN = "iter_backup_files"
    def call(self, inp, inputs, idx=0):
        d = _j.loads(inp)
        td = _Path(tempfile.mkdtemp())
        for e in d.get("tree", []):
            p = td / e[0]
            if e[1] == "dir": p.mkdir(parents=True, exist_ok=True)
            else:
                p.parent.mkdir(parents=True, exist_ok=True)
                p.write_bytes((e[2] if len(e) > 2 else "").encode("utf-8"))
        out = td / d.get("out_rel", "out.zip")
        return sorted(rel.as_posix() for _abs, rel in self._fn(td, out))
    def norm(self, c, result):
        c.valstr(_j.dumps(result, separators=(",", ":"), ensure_ascii=False))
_t = _Twin(); trace = _t.trace; run = _t.run
