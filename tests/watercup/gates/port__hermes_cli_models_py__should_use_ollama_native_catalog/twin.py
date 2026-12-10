'''twin for hermes_cli/models.py:should_use_ollama_native_catalog.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/models.py"
    PY_FN = "should_use_ollama_native_catalog"
    C_FN = "ml34_should_use_ollama_native_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        import hermes_cli.models_local as _ml
        _o1 = getattr(_ml, "_root_for_ollama_native_api", None)
        _o2 = getattr(_ml, "_NEVER_OLLAMA_PROVIDERS", None)
        _o3 = getattr(_ml, "_configured_ollama_base_url", None)
        _o4 = getattr(_ml, "_same_ollama_native_root", None)
        _o5 = getattr(_ml, "probe_ollama_local_models", None)
        _o6 = getattr(_ml, "_LOCAL_LIKE_PROVIDERS", None)
        _o7 = getattr(_ml, "_OLLAMA_DEFAULT_PORT", None)
        if _o1 is not None: _ml._root_for_ollama_native_api = lambda b: fx.get("root")
        if _o2 is not None: _ml._NEVER_OLLAMA_PROVIDERS = frozenset({"anthropic", "gemini", "ollama-cloud", "openai", "openai-codex", "nous", "openrouter"})
        if _o3 is not None: _ml._configured_ollama_base_url = lambda: fx.get("configured_base")
        if _o4 is not None: _ml._same_ollama_native_root = lambda a, b: bool(fx.get("same_root"))
        if _o5 is not None: _ml.probe_ollama_local_models = lambda *a, **k: (["m"] if fx.get("probe_ok") else None)
        if _o6 is not None: _ml._LOCAL_LIKE_PROVIDERS = frozenset({"", "llamacpp", "llama.cpp", "local", "vllm", "llama-cpp", "custom"})
        try:
            return "true" if _ml.should_use_ollama_native_catalog(fx.get("provider"), fx.get("base_url")) else "false"
        finally:
            if _o1 is not None: _ml._root_for_ollama_native_api = _o1
            if _o2 is not None: _ml._NEVER_OLLAMA_PROVIDERS = _o2
            if _o3 is not None: _ml._configured_ollama_base_url = _o3
            if _o4 is not None: _ml._same_ollama_native_root = _o4
            if _o5 is not None: _ml.probe_ollama_local_models = _o5
            if _o6 is not None: _ml._LOCAL_LIKE_PROVIDERS = _o6
            if _o7 is not None: _ml._OLLAMA_DEFAULT_PORT = _o7

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
