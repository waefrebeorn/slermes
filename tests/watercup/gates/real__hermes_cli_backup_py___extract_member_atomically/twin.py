"""twin: _extract_member_atomically."""
import json as _j, os, stat as _stat, tempfile, zipfile
from pathlib import Path as _Path
from watercup_twin_runtime import TwinBase
class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/backup_restore.py"; PY_FN = "_extract_member_atomically"
    C_FN = "extract_member_atomically"
    def call(self, inp, inputs, idx=0):
        d = _j.loads(inp)
        td = _Path(tempfile.mkdtemp())
        zp = td / "a.zip"
        with zipfile.ZipFile(zp, "w") as zf: zf.writestr(d.get("member", ""), d.get("content", ""))
        target = td / "target.txt"
        if d.get("target_exists"):
            target.write_text(d.get("target_content", ""), encoding="utf-8")
            if d.get("target_mode") is not None: os.chmod(target, int(d["target_mode"]))
        with zipfile.ZipFile(zp) as zf:
            self._fn(zf, d.get("member", ""), target, d.get("new_file_mode"))
        return [target.read_text(encoding="utf-8"), _stat.S_IMODE(target.stat().st_mode)]
    def norm(self, c, result):
        c.valstr(_j.dumps(result, separators=(",", ":"), ensure_ascii=False))
_t = _Twin(); trace = _t.trace; run = _t.run
