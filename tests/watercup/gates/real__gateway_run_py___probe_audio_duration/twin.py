"""twin for gateway/run.py:_probe_audio_duration."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "gateway/run.py"
    PY_FN = "_probe_audio_duration"
    C_FN = "gw_wav_duration_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        import asyncio as _aio
        import wave as _wave
        path = Path(tempfile.mkdtemp(prefix="wc_wav_")) / "a.wav"
        with _wave.open(str(path), "wb") as wf:
            wf.setnchannels(1)
            wf.setsampwidth(2)
            wf.setframerate(int(fx.get("rate") or 8000))
            wf.writeframes(b"\x00\x00" * int(fx.get("frames") or 0))
        r = _aio.run(self._fn(str(path)))
        return "none" if r is None else r

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
