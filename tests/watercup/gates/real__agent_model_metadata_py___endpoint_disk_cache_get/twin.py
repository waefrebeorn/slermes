"""twin for agent/model_metadata.py:_endpoint_disk_cache_get (memo built from ages)."""
import json
import os
import shutil
import tempfile
import time

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/model_metadata.py"
    PY_FN = "_endpoint_disk_cache_get"
    C_FN = "mm_endpoint_disk_cache_get"

    def call(self, inp, inputs, idx=0):
        spec = json.loads(inp)
        home = tempfile.mkdtemp(prefix="wc_eg_")
        try:
            os.environ["HERMES_HOME"] = home
            path = self._mod._get_endpoint_metadata_cache_path()
            os.makedirs(str(path.parent), exist_ok=True)
            now = time.time()
            doc = {}
            for e in spec.get("entries") or []:
                doc[e["key"]] = {"at": now - float(e.get("age", 0)), "models": e.get("models")}
            with open(path, "w", encoding="utf-8") as f:
                json.dump(doc, f)
            models = self._mod._endpoint_disk_cache_get(spec.get("normalized", ""))
            return "NONE" if models is None else json.dumps(models, separators=(",", ":"))
        finally:
            shutil.rmtree(home, ignore_errors=True)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
