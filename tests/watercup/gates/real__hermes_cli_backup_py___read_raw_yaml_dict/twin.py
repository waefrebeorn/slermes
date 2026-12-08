"""twin: _read_raw_yaml_dict."""
import json as _j, os, tempfile
from pathlib import Path as _Path
from watercup_twin_runtime import TwinBase
class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/backup.py"; PY_FN = "_read_raw_yaml_dict"
    C_FN = "read_raw_yaml_dict"
    NORM_NONE = True
    def call(self, inp, inputs, idx=0):
        d = _j.loads(inp)
        fd, p = tempfile.mkstemp(suffix=".yaml")
        try:
            os.write(fd, d.get("content", "").encode("utf-8"))
            os.close(fd)
            return self._fn(_Path(p))
        finally:
            try: os.unlink(p)
            except OSError: pass
    def norm(self, c, result):
        c.valstr("null" if result is None else _j.dumps(result, separators=(",", ":"), ensure_ascii=False))
_t = _Twin(); trace = _t.trace; run = _t.run
