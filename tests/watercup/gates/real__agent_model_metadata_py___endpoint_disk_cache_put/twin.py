"""twin for agent/model_metadata.py:_endpoint_disk_cache_put."""
import json
import os
import shutil
import tempfile
import time

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/model_metadata.py"
    PY_FN = "_endpoint_disk_cache_put"
    C_FN = "mm_endpoint_disk_cache_put"

    def call(self, inp, inputs, idx=0):
        spec = json.loads(inp)
        home = tempfile.mkdtemp(prefix="wc_ep_")
        try:
            os.environ["HERMES_HOME"] = home
            path = self._mod._get_endpoint_metadata_cache_path()
            os.makedirs(str(path.parent), exist_ok=True)
            if spec.get("raw_file"):
                with open(path, "w", encoding="utf-8") as f:
                    f.write(spec["raw_file"])
            else:
                now = time.time()
                doc = {}
                for e in spec.get("entries") or []:
                    doc[e["key"]] = {"at": now - float(e.get("age", 0)), "models": e.get("models")}
                with open(path, "w", encoding="utf-8") as f:
                    json.dump(doc, f)
            self._mod._endpoint_disk_cache_put(spec.get("normalized", ""), spec.get("models") or {})
            with open(path, encoding="utf-8-sig") as f:
                doc = json.load(f)
            rows = []
            for k in sorted(doc):
                e = doc[k]
                if isinstance(e, dict):
                    rows.append(f"{k}=[{','.join(e.keys())}]" + json.dumps(e.get("models"), separators=(",", ":")))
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
