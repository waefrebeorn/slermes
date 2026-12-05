"""twin for hermes_cli/skin_engine.py:_load_skin_from_yaml.

The reference takes a PATH, so each fixture is written to a temp file first -- the same file the C
side reads. The cup is canonical JSON (sorted keys, no spaces) or "null": the function answers None
for a missing file, unparseable YAML, a non-mapping, and a mapping without "name", so those four
cases must all produce "null" on BOTH sides -- and a mapping WITH "name" must produce its content.
"""
import base64
import json
import os
import tempfile

from watercup_twin_runtime import TwinBase


def _canon(v):
    if isinstance(v, dict):
        return "{" + ",".join(json.dumps(str(k), ensure_ascii=False) + ":" + _canon(val)
                              for k, val in sorted(v.items(), key=lambda kv: str(kv[0]))) + "}"
    if isinstance(v, (list, tuple)):
        return "[" + ",".join(_canon(x) for x in v) + "]"
    if isinstance(v, bool):
        return "true" if v else "false"
    if v is None:
        return "null"
    if isinstance(v, float):
        return repr(v)
    if isinstance(v, int):
        return str(v)
    return json.dumps(v, ensure_ascii=False)


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/profile_distribution.py"
    PY_FN = "read_manifest"

    def call(self, inp, inputs, idx=0):
        from pathlib import Path
        raw = base64.b64decode(inp)
        d = tempfile.mkdtemp(prefix="wc_pdm_")
        path = os.path.join(d, "distribution.yaml")
        try:
            with open(path, "wb") as fh:
                fh.write(raw)
            try:
                got = self._mod.read_manifest(Path(d))
            except Exception:
                return "error"
        finally:
            try:
                os.unlink(path)
                os.rmdir(d)
            except OSError:
                pass
        return "null" if got is None else _canon(got.to_dict())

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
