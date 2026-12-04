"""twin for agent/model_metadata.py:_load_model_metadata_disk_cache."""
import json
import os
import shutil
import tempfile

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/model_metadata.py"
    PY_FN = "_load_model_metadata_disk_cache"
    C_FN = "mm_load_model_metadata_disk_cache"

    def call(self, inp, inputs, idx=0):
        spec = json.loads(inp)
        home = tempfile.mkdtemp(prefix="wc_lm_")
        try:
            os.environ["HERMES_HOME"] = home
            path = self._mod._get_model_metadata_cache_path()
            os.makedirs(str(path.parent), exist_ok=True)
            if isinstance(spec.get("file"), str):
                with open(path, "w", encoding="utf-8") as f:
                    f.write(spec["file"])
            doc = self._mod._load_model_metadata_disk_cache()
            rows = sorted(f"{k}={json.dumps(v, separators=(',', ':'))}" for k, v in doc.items())
            return ";".join(rows) or "EMPTY"
        finally:
            shutil.rmtree(home, ignore_errors=True)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
