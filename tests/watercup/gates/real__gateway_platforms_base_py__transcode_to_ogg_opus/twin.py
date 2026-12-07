"""twin for gateway/platforms/base.py:transcode_to_ogg_opus."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "gateway/platforms/base.py"
    PY_FN = "transcode_to_ogg_opus"
    C_FN = "gw_transcode_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import shutil as _shutil
        import subprocess as _sp
        root = Path(r"C:/Users/eman5/AppData/Local/hermes/cache/scratch/wc_cache_root")
        root.mkdir(parents=True, exist_ok=True)
        saved = (_shutil.which, _sp.run, tempfile.mkstemp)
        try:
            _shutil.which = lambda name: "ffmpeg" if fx.get("ffmpeg_found") else None
            def _run(argv, **kw):
                if fx.get("size_positive"):
                    Path(argv[-1]).write_bytes(b"x")
                return types.SimpleNamespace(returncode=int(fx.get("rc") or 0), stderr=b"")
            _sp.run = _run
            _tf_path = str(root / "voice_transcode_X.ogg")
            _sp.run = _run
            tempfile.mkstemp = lambda prefix="", suffix="": (os.open(_tf_path, os.O_CREAT | os.O_WRONLY), _tf_path)
            src = str(root / (fx.get("src_name") or "in.mp3"))
            Path(src).write_bytes(b"src")
            out_rel = fx.get("output_name")
            out = str(root / out_rel) if out_rel else None
            r = self._fn(src, output_path=out)
            if r is None:
                return "none"
            return r.replace("\\", "/").replace(str(root).replace("\\", "/"), "ROOT")
        finally:
            (_shutil.which, _sp.run, tempfile.mkstemp) = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
