"""twin for agent/pet/store.py:InstalledPet.exists."""
from pathlib import Path as _P

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/pet/store.py"
    PY_FN = "InstalledPet.exists"
    C_FN = "pet_sprite_exists"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        import tempfile as _tf
        fx = _json.loads(inp)
        mod = _sys.modules.get("agent.pet.store")
        root = _P(_tf.mkdtemp(prefix="wc_pet_"))
        sheet = root / "spritesheet.png"
        if fx.get("file"):
            sheet.write_bytes(b"x")
        obj = mod.InstalledPet.__new__(mod.InstalledPet)
        sa = object.__setattr__
        sa(obj, "spritesheet", sheet)
        return "true" if obj.exists else "false"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
