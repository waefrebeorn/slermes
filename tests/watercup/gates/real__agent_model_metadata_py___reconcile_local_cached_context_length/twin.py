"""twin for agent/model_metadata.py:_reconcile_local_cached_context_length.

The live probe is injected by replacing the module's _query_local_context_length, the same
seam the C side gets through mm_set_local_probe_hook: both sides are asked the identical
question and neither touches a socket.
"""
import json
import os
import shutil
import tempfile

import yaml

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/model_metadata.py"
    PY_FN = "_reconcile_local_cached_context_length"
    C_FN = "mm_reconcile_local_cached_context_length"

    def call(self, inp, inputs, idx=0):
        spec = json.loads(inp)
        home = tempfile.mkdtemp(prefix="wc_rc_")
        original = self._mod._query_local_context_length
        try:
            path = os.path.join(home, "context_length_cache.yaml")
            if spec.get("file"):
                with open(path, "w", encoding="utf-8") as f:
                    f.write(spec["file"])
            os.environ["HERMES_HOME"] = home
            live = spec.get("live")
            self._mod._query_local_context_length = lambda *a, **k: live
            ret = self._mod._reconcile_local_cached_context_length(
                spec.get("model", ""), spec.get("base_url", ""), int(spec.get("cached", 0)), api_key="")
            parts = [f"ret={json.dumps(ret)}|"]
            if os.path.exists(path):
                with open(path, encoding="utf-8-sig") as f:
                    doc = yaml.safe_load(f) or {}
                rows = []
                for section in ("context_lengths", "bedrock_confirmed_v1"):
                    sec = doc.get(section)
                    if isinstance(sec, dict):
                        for k, v in sec.items():
                            rows.append(f"{section}.{k}={json.dumps(v, separators=(',', ':'))}")
                rows.sort()
                parts = [parts[0] + ";".join(rows)]
            return parts[0]
        finally:
            self._mod._query_local_context_length = original
            shutil.rmtree(home, ignore_errors=True)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
