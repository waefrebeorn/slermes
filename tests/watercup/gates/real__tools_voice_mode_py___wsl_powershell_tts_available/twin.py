"""twin for speech/voice/mode.py:_wsl_powershell_tts_available."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "speech/voice/mode.py"
    PY_FN = "_wsl_powershell_tts_available"
    C_FN = "_wsl_powershell_tts_available"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        saved_is_wsl = None
        try:
            import speech.voice.mode as _m
            import importlib
            src = None
            for _name in ("tools.environment_probe", "agent.environment", "utils.environment", "hermes_cli.environment"):
                try:
                    src = importlib.import_module(_name)
                    if hasattr(src, "is_wsl"):
                        break
                    src = None
                except Exception:
                    continue
            if src is not None:
                saved_is_wsl = src.is_wsl
                src.is_wsl = lambda: False
            mod_is_wsl = getattr(self._mod, "is_wsl", None)
            saved_mod = mod_is_wsl
            if mod_is_wsl is not None:
                self._mod.is_wsl = lambda: False
            return str(self._fn())
        finally:
            if saved_is_wsl is not None:
                src.is_wsl = saved_is_wql if False else saved_is_wsl
            if mod_is_wsl is not None:
                self._mod.is_wsl = saved_mod

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
