"""twin for agent/model_metadata_cache.py:_write_context_cache ({"cache":..,"confirmed":..})."""
import json
import os
import shutil
import tempfile

import yaml

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/model_metadata_cache.py"
    PY_FN = "_write_context_cache"
    C_FN = "mm_write_context_cache"

    def call(self, inp, inputs, idx=0):
        spec = json.loads(inp)
        home = tempfile.mkdtemp(prefix="wc_wr_")
        try:
            os.environ["HERMES_HOME"] = home
            self._mod._write_context_cache(spec.get("cache") or {}, spec.get("confirmed") or None)
            path = os.path.join(home, "context_length_cache.yaml")
            with open(path, encoding="utf-8-sig") as f:
                doc = yaml.safe_load(f) or {}
            parts = []
            for section in ("context_lengths", "bedrock_confirmed_v1"):
                sec = doc.get(section)
                if isinstance(sec, dict):
                    for k, v in sec.items():
                        parts.append(f"{section}.{k}={json.dumps(v, separators=(',', ':'))}")
            parts.sort()
            return ";".join(parts)
        finally:
            shutil.rmtree(home, ignore_errors=True)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
