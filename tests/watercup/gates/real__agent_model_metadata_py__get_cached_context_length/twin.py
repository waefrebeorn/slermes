"""twin for agent/model_metadata.py:get_cached_context_length.

Both the plain and the bedrock_confirmed answer are asked of the reference, because the confirmed
read is a PROVENANCE check: a generic write revokes the marker, so the same number must be refused.
"""
import json
import os
import shutil
import tempfile

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/model_metadata.py"
    PY_FN = "get_cached_context_length"
    C_FN = "get_cached_context_length_ex"

    def call(self, inp, inputs, idx=0):
        spec = json.loads(inp)
        mm = self._mod
        home = tempfile.mkdtemp(prefix="wc_gcc_py_")
        old = os.environ.get("HERMES_HOME")
        os.environ["HERMES_HOME"] = home
        try:
            for w in spec.get("write") or []:
                mm.save_context_length(w.get("model", ""), w.get("base_url", ""),
                                       int(w.get("length", 0)), source=w.get("source", ""))
            mfw = spec.get("marker_for_written", "__absent__")
            if mfw != "__absent__":
                # Apply the marker to the key that was actually written, so the fixture never
                # re-implements the key normalisation (bedrock:// loses its slashes).
                path = mm._get_context_cache_path()
                doc = {}
                if os.path.exists(str(path)):
                    try:
                        import yaml
                        with open(str(path), encoding="utf-8-sig") as f:
                            doc = yaml.safe_load(f) or {}
                    except Exception:
                        doc = {}
                if not isinstance(doc, dict):
                    doc = {}
                keys = list((doc.get("context_lengths") or {}).keys())
                doc["bedrock_confirmed_v1"] = {keys[0]: mfw} if keys else {}
                with open(str(path), "w", encoding="utf-8") as f:
                    json.dump(doc, f)
            model = spec.get("model", "")
            url = spec.get("base_url", "")
            plain = mm.get_cached_context_length(model, url)
            conf = mm.get_cached_context_length(model, url, bedrock_confirmed=True)
            return f"{'None' if plain is None else plain}|{'None' if conf is None else conf}"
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
