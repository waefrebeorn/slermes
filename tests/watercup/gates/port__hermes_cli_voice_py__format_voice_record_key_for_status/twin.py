'''twin for hermes_cli/voice.py:format_voice_record_key_for_status.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/voice.py"
    PY_FN = "format_voice_record_key_for_status"
    C_FN = "vc38_format_record_key_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.voice")
        _orig = getattr(mod, "normalize_voice_record_key_for_prompt_toolkit", None)
        if _orig is not None:
            mod.normalize_voice_record_key_for_prompt_toolkit = lambda raw: fx.get("normalized") or ""
        try:
            return mod.format_voice_record_key_for_status(fx.get("raw") or "")
        finally:
            if _orig is not None:
                mod.normalize_voice_record_key_for_prompt_toolkit = _orig

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
