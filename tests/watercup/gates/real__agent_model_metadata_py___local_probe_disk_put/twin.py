"""twin for agent/model_metadata.py:_local_probe_disk_put.

The memo is built from AGES, not dates, so the TTL boundary is testable without waiting: both
sides write ts = now - age and then only the surviving key set, the field ORDER and the values
are compared (never the ts value itself, which is a wall clock).
"""
import json
import os
import shutil
import tempfile
import time

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/model_metadata.py"
    PY_FN = "_local_probe_disk_put"
    C_FN = "mm_local_probe_disk_put"

    def call(self, inp, inputs, idx=0):
        spec = json.loads(inp)
        home = tempfile.mkdtemp(prefix="wc_pp_")
        try:
            os.environ["HERMES_HOME"] = home
            path = self._mod._local_probe_disk_cache_path()
            os.makedirs(os.path.dirname(str(path)), exist_ok=True)
            if spec.get("raw_file"):
                with open(path, "w", encoding="utf-8") as f:
                    f.write(spec["raw_file"])
            else:
                now = time.time()
                doc = {}
                for e in spec.get("entries") or []:
                    doc[e["key"]] = {"value": e.get("value"), "ts": now - float(e.get("age", 0))}
                with open(path, "w", encoding="utf-8") as f:
                    json.dump(doc, f)
            self._mod._local_probe_disk_put(spec.get("kind", ""), spec.get("key", ""), spec.get("value"))
            with open(path, encoding="utf-8-sig") as f:
                doc = json.load(f)
            rows = []
            for k in sorted(doc):
                e = doc[k]
                if isinstance(e, dict):
                    fields = ",".join(e.keys())
                    rows.append(f"{k}=[{fields}]" + json.dumps(e.get("value"), separators=(",", ":")))
                else:
                    rows.append(f"{k}=<{json.dumps(e, separators=(',', ':'))}>")
            return ";".join(rows) or "EMPTY"
        finally:
            shutil.rmtree(home, ignore_errors=True)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
