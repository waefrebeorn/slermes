"""twin for agent/learning_mutations.py:_delete_skill (thin: shared runtime, cross-OS)."""
import json as _json

from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "agent/learning_mutations.py"
    PY_FN = "_delete_skill"
    C_FN = "_delete_skill"

    def norm(self, c, result):
        # str(dict) is a Python repr with single quotes; the C returns JSON. Compare like with like.
        c.valstr(_json.dumps(result, ensure_ascii=False, separators=(",", ":"), sort_keys=False))


_t = _Twin()
trace = _t.trace
run = _t.run
