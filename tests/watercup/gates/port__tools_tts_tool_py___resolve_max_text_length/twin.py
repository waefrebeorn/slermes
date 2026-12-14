'''twin for tools/tts_tool.py:_resolve_max_text_length.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'speech/synthesis/delivery.py'
    PY_FN = '_resolve_max_text_length'
    C_FN = 'tts47_resolve_max_text_length_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        import os as _os
        fx = _json.loads(inp)
        mod = self._mod
        import speech.synthesis.providers as _prov
        _g = mod._resolve_max_text_length.__globals__
        _saved = {}
        for _k in ("_section", "ELEVENLABS_MODEL_MAX_TEXT_LENGTH", "PROVIDER_MAX_TEXT_LENGTH", "BUILTIN_TTS_PROVIDERS", "_get_named_provider_config", "_is_command_provider_config", "FALLBACK_MAX_TEXT_LENGTH", "DEFAULT_COMMAND_TTS_MAX_TEXT_LENGTH"):
            _saved[_k] = _g.get(_k)
        _g["_section"] = lambda cfg, k: fx.get("prov_cfg") or {}
        _g["ELEVENLABS_MODEL_MAX_TEXT_LENGTH"] = dict(fx.get("model_table") or {})
        _g["PROVIDER_MAX_TEXT_LENGTH"] = dict(fx.get("provider_table") or {})
        _g["BUILTIN_TTS_PROVIDERS"] = set(fx.get("builtin") or [])
        _g["_get_named_provider_config"] = lambda cfg, k: {} if (fx.get("named_kind") or "none") == "none" else {"max_text_length": fx.get("named_max")}
        _g["_is_command_provider_config"] = lambda c: (fx.get("named_kind") or "none") == "command" and bool(c)
        _g["FALLBACK_MAX_TEXT_LENGTH"] = fx.get("fallback") or 0
        _g["DEFAULT_COMMAND_TTS_MAX_TEXT_LENGTH"] = fx.get("default_command") or 0
        _op = getattr(_prov, "DEFAULT_ELEVENLABS_MODEL_ID", None)
        if _op is not None:
            _prov.DEFAULT_ELEVENLABS_MODEL_ID = fx.get("default_model") or ""
        try:
            r = mod._resolve_max_text_length(fx.get("provider"), {"x": 1})
        finally:
            for _k, _v in _saved.items():
                if _v is not None:
                    _g[_k] = _v
            if _op is not None:
                _prov.DEFAULT_ELEVENLABS_MODEL_ID = _op
        return str(r)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
