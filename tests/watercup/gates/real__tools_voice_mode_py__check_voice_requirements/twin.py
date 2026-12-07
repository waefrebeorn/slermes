"""twin for speech/voice/mode.py:check_voice_requirements."""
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
    PY_FN = "check_voice_requirements"
    C_FN = "check_voice_requirements"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        import speech.transcription.transcriber as tr
        saved = {}
        for attr, val in {
            "_load_stt_config": lambda: {},
            "is_stt_enabled": lambda cfg: False,
            "_get_provider": lambda cfg: None,
        }.items():
            saved[attr] = getattr(tr, attr, None)
            if saved[attr] is not None:
                setattr(tr, attr, val)
        try:
            r = self._fn()
            return "%s|%s" % (str(r.get("available")), str(r.get("stt_available"))) if isinstance(r, dict) else str(r)
        except Exception as exc:
            return "exc:%s" % type(exc).__name__
        finally:
            for attr, old in saved.items():
                if old is not None:
                    setattr(tr, attr, old)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
