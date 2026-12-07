"""twin for hermes_cli/cli_commands_mixin.py:_handle_hatch_command."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/cli_commands_mixin.py"
    PY_FN = "_handle_hatch_command"
    C_FN = "_handle_hatch_command"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "_handle_hatch_command" in vars(_v):
                owner_cls = _v
                break
        mod = self._mod
        calls = []
        saved_cp = getattr(mod, "_cp", None)
        pet_stub = types.ModuleType("agent.pet.store")
        saved_pet = sys.modules.get("agent.pet.store")
        gen_stub = types.ModuleType("agent.pet.generate")
        gen_stub.orchestrate = lambda *a, **kw: calls.append("orch")
        img_stub = types.ModuleType("agent.pet.generate.imagegen")
        class _GenErr(Exception):
            pass
        img_stub.GenerationError = _GenErr
        pets_stub = types.ModuleType("hermes_cli.pets")
        pets_stub._set_active = lambda *a, **kw: None
        saved_gen = sys.modules.get("agent.pet.generate")
        saved_img = sys.modules.get("agent.pet.generate.imagegen")
        saved_pets = sys.modules.get("hermes_cli.pets")
        obj = object.__new__(owner_cls)
        try:
            sys.modules["agent.pet.store"] = pet_stub
            sys.modules["agent.pet.generate"] = gen_stub
            sys.modules["agent.pet.generate.imagegen"] = img_stub
            sys.modules["hermes_cli.pets"] = pets_stub
            if saved_cp is not None:
                mod._cp = lambda *a, **kw: calls.append(a)
            obj._prompt_text_input = lambda prompt: calls.append("prompted") or ""
            obj._handle_hatch_command(fx.get("cmd") or "/hatch")
            return "prompted" if "prompted" in calls else "silent"
        finally:
            for _n, _s in (("agent.pet.store", saved_pet), ("agent.pet.generate", saved_gen), ("agent.pet.generate.imagegen", saved_img), ("hermes_cli.pets", saved_pets)):
                if _s is None:
                    sys.modules.pop(_n, None)
                else:
                    sys.modules[_n] = _s
            if saved_cp is not None:
                mod._cp = saved_cp

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
