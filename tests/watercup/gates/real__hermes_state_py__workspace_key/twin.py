"""twin for persistence/conversation/sessions.py:workspace_key -- (row.get(git_repo_root) or "").strip() or (row.get(cwd) or "").strip() or None."""
import json as _j
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "persistence/conversation/sessions.py"
    PY_FN = "workspace_key"
    C_FN = "cs_workspace_key_json"

    def call(self, inp, inputs, idx=0):
        return self._fn(_j.loads(inp))

    # This port returns JSON, where null is a VALUE ("null"), not an empty string. TwinBase
    # renders a None result as "" unless NORM_NONE is set, which made exactly the two
    # None-returning fixtures disagree with a correct port.
    NORM_NONE = True

    def norm(self, c, result):
        c.valstr(_j.dumps(result))


_t = _Twin()
trace = _t.trace
run = _t.run
