"""twin for agent/context_pin.py:advertised_context_length.

Caches are written with the REFERENCE's own save/write helpers into a fresh home, so the reader is
asked about files its own writer produced.
"""
import json
import os
import shutil
import tempfile

import agent.context_pin as cp

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/context_pin.py"
    PY_FN = "advertised_context_length"
    C_FN = "w6_contextpin_633375_advertised_context_length"

    def call(self, inp, inputs, idx=0):
        spec = json.loads(inp)
        mm = self._mod.__dict__.get("model_metadata")
        if mm is None:
            import agent.model_metadata as mm
        home = tempfile.mkdtemp(prefix="wc_acl_py_")
        old = os.environ.get("HERMES_HOME")
        os.environ["HERMES_HOME"] = home
        try:
            for e in spec.get("cache") or []:
                mm.save_context_length(e.get("model", ""), e.get("base_url", ""), int(e.get("length", 0)))
            disk = spec.get("disk")
            if disk:
                path = mm._get_model_metadata_cache_path()
                os.makedirs(os.path.dirname(str(path)), exist_ok=True)
                with open(path, "w", encoding="utf-8") as f:
                    json.dump(disk, f)
            v = cp.advertised_context_length(spec.get("model", ""), spec.get("base_url", ""))
            return "None" if v is None else str(v)
        finally:
            if old is None:
                os.environ.pop("HERMES_HOME", None)
            else:
                os.environ["HERMES_HOME"] = old
            shutil.rmtree(home, ignore_errors=True)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
