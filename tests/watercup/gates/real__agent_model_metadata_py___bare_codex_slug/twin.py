"""twin for agent/model_metadata.py:_bare_codex_slug (1 str arg)."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/model_metadata.py"
    PY_FN = "_bare_codex_slug"
    C_FN = "mm_bare_codex_slug"

    def call(self, inp, inputs, idx=0):
        r = self._mod._bare_codex_slug(inp)
        return r if isinstance(r, str) else ("" if r is None else str(r))

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
