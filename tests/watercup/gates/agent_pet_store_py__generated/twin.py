"""twin for agent/pet/store.py:InstalledPet.generated."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/pet/store.py"
    PY_FN = "InstalledPet.generated"
    C_FN = "pet_is_generated_value"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("agent.pet.store")
        obj = mod.InstalledPet.__new__(mod.InstalledPet)
        object.__setattr__(obj, "created_by", fx.get("created_by") or "")
        return "true" if obj.generated else "false"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
