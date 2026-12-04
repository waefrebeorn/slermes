"""twin for agent/model_metadata.py:_model_metadata_disk_cache_age_seconds."""
import json
import os
import shutil
import tempfile
import time

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/model_metadata.py"
    PY_FN = "_model_metadata_disk_cache_age_seconds"
    C_FN = "mm_model_metadata_disk_cache_age_seconds"

    def call(self, inp, inputs, idx=0):
        spec = json.loads(inp)
        home = tempfile.mkdtemp(prefix="wc_age_")
        try:
            os.environ["HERMES_HOME"] = home
            path = self._mod._get_model_metadata_cache_path()
            os.makedirs(str(path.parent), exist_ok=True)
            off = spec.get("mtime_offset")
            if off is not None:
                with open(path, "w", encoding="utf-8") as f:
                    f.write("{}")
                t = time.time() + float(off)
                os.utime(path, (t, t))
            age = self._mod._model_metadata_disk_cache_age_seconds()
            return "NONE" if age is None else str(int(age + 0.5))
        finally:
            shutil.rmtree(home, ignore_errors=True)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
