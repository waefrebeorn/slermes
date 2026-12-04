"""twin for agent/model_metadata.py:_local_probe_disk_get (memo built from ages, not dates)."""
import json
import os
import shutil
import tempfile
import time

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/model_metadata.py"
    PY_FN = "_local_probe_disk_get"
    C_FN = "mm_local_probe_disk_get"

    def call(self, inp, inputs, idx=0):
        spec = json.loads(inp)
        home = tempfile.mkdtemp(prefix="wc_pg_")
        try:
            os.environ["HERMES_HOME"] = home
            path = self._mod._local_probe_disk_cache_path()
            os.makedirs(path.parent, exist_ok=True)
            now = time.time()
            doc = {}
            for e in spec.get("entries") or []:
                doc[e["key"]] = {"value": e.get("value"), "ts": now - float(e.get("age", 0))}
            with open(path, "w", encoding="utf-8") as f:
                json.dump(doc, f)
            got = self._mod._local_probe_disk_get(spec.get("kind", ""), spec.get("key", ""))
            return "NONE" if got is None else json.dumps(got, separators=(",", ":"))
        finally:
            shutil.rmtree(home, ignore_errors=True)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
