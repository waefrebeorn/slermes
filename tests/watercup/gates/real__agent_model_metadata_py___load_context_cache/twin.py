"""twin for agent/model_metadata.py:_load_context_cache (cache file bytes as the argument)."""
import json
import os
import shutil
import tempfile

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/model_metadata.py"
    PY_FN = "_load_context_cache"
    C_FN = "mm_load_context_cache"

    def call(self, inp, inputs, idx=0):
        home = tempfile.mkdtemp(prefix="wc_home_")
        try:
            payload = inp[5:] if inp.startswith("@bom:") else inp
            data = payload.encode("utf-8")
            if inp.startswith("@bom:"):
                data = b"\xef\xbb\xbf" + data
            with open(os.path.join(home, "context_length_cache.yaml"), "wb") as f:
                f.write(data)
            os.environ["HERMES_HOME"] = home
            cache = self._mod._load_context_cache()
            parts = [f"{k}={json.dumps(v, separators=(',', ':'))}" for k, v in cache.items()]
            parts.sort()
            return ";".join(parts)
        finally:
            shutil.rmtree(home, ignore_errors=True)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
