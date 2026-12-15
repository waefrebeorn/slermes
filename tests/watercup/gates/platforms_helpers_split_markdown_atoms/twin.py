"""twin for gateway/platforms/helpers.py::split_markdown_atoms.

OBSERVABLE = the atom list as a JSON array, matching what the harness renders from the C char** list.
The old twin mirrored a traced copy of the C control flow and its fixtures had no fences, tables or blank lines.
"""
import json as _json

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "gateway/platforms/helpers.py"
    PY_FN = "split_markdown_atoms"
    C_FN = "helpers_md_split_markdown_atoms"

    def call(self, inp, inputs, idx=0):
        text = inp
        if isinstance(text, str) and text.startswith('"'):
            try:
                text = _json.loads(text)
            except Exception:
                pass
        return _json.dumps(list(self._fn("" if text is None else str(text))), ensure_ascii=True)

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else "[]")


_t = _Twin()
trace = _t.trace
run = _t.run
