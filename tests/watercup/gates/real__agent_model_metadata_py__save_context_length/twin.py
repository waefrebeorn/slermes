"""twin for agent/model_metadata.py:save_context_length (fixture carries the initial file)."""
import json
import os
import shutil
import tempfile

import yaml

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/model_metadata.py"
    PY_FN = "save_context_length"
    C_FN = "mm_save_context_length"

    def call(self, inp, inputs, idx=0):
        spec = json.loads(inp)
        home = tempfile.mkdtemp(prefix="wc_sv_")
        try:
            path = os.path.join(home, "context_length_cache.yaml")
            if spec.get("file"):
                with open(path, "w", encoding="utf-8") as f:
                    f.write(spec["file"])
            os.environ["HERMES_HOME"] = home
            self._mod.save_context_length(
                spec.get("model", ""), spec.get("base_url", ""),
                int(spec.get("length", 0)), source=spec.get("source", ""))
            if not os.path.exists(path):
                return ""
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
