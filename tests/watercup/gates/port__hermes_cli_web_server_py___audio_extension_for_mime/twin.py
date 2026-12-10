'''twin for hermes_cli/web_server.py:_audio_extension_for_mime.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/web_server.py"
    PY_FN = "_audio_extension_for_mime"
    C_FN = "ws39_audio_extension_for_mime_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        import hermes_cli.web_routers.audio as _au
        _orig = getattr(_au, "_AUDIO_MIME_EXTENSIONS", None)
        if _orig is not None:
            _au._AUDIO_MIME_EXTENSIONS = fx.get("ext_map") or {}
        try:
            return _au._audio_extension_for_mime(fx.get("mime_type"))
        finally:
            if _orig is not None:
                _au._AUDIO_MIME_EXTENSIONS = _orig

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
