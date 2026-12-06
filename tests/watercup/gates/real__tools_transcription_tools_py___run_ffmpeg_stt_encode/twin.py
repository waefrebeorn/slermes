"""twin for tools/transcription_tools.py:_run_ffmpeg_stt_encode (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "speech/transcription/audio.py"
    PY_FN = "_run_ffmpeg_stt_encode"
    C_FN = "trt_run_ffmpeg_stt_encode"

    def norm(self, c, result):
        c.valstr(str(int(result)) if isinstance(result, (int, bool)) and not isinstance(result, str) else ("0" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
