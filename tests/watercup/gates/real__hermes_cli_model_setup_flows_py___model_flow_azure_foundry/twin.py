"""twin: _model_flow_azure_foundry."""
import copy as _cp, json as _j, sys, types as _types
from watercup_twin_runtime import TwinBase
def _mkpatch(saved):
    def patch(mod, name, fn):
        saved.append((mod, name, getattr(mod, name, None)))
        setattr(mod, name, fn)
    return patch
def _restore(saved):
    for mod, name, old in reversed(saved): setattr(mod, name, old)
class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/model_setup_flows_azure.py"; PY_FN = "_model_flow_azure_foundry"
    C_FN = "msf_model_flow_azure_foundry"
    def call(self, inp, inputs, idx=0):
        d = _j.loads(inp)
        events = []
        saved = []
        patch = _mkpatch(saved)
        import hermes_cli.azure_detect as AD, hermes_cli.config as Cfg, hermes_cli.model_setup_flows_azure as AF
        _asks = list(d.get("asks") or [])
        def _ask_stub(prompt_, **k):
            v = _asks.pop(0) if _asks else None
            events.append(["ask", v])
            return v
        patch(AF, "_ask", _ask_stub)
        patch(AF, "_say", lambda *a, **k: None)
        _env = {"AZURE_FOUNDRY_API_KEY": d.get("env_api_key"), "OPENAI_BASE_URL": d.get("env_openai_base"), "OPENAI_API_KEY": d.get("env_openai_key")}
        patch(Cfg, "get_env_value", lambda k, *a, **kw: _env.get(k))
        def _save_env(k, v):
            events.append(["save_env", k, v])
        patch(Cfg, "save_env_value", _save_env)
        _det = d.get("detect") or {}
        patch(AD, "detect", lambda url, api_key=None, token_provider=None: _types.SimpleNamespace(models=_det.get("models") or [], api_mode=_det.get("api_mode") or "", reason=_det.get("reason") or ""))
        patch(AD, "lookup_context_length", lambda *a, **k: d.get("ctx_len"))
        _entra_key = "agent.azure_identity_adapter"
        _old_mod = sys.modules.get(_entra_key)
        _entra = d.get("entra") or {}
        if _entra.get("adapter_missing"):
            sys.modules[_entra_key] = None
        else:
            _stub = _types.ModuleType(_entra_key)
            _stub.SCOPE_AI_AZURE_DEFAULT = _entra.get("scope_default", "https://ai.azure.com/.default")
            _stub.EntraIdentityConfig = lambda scope=None, **k: _types.SimpleNamespace(scope=scope)
            _stub.has_azure_identity_installed = lambda: bool(_entra.get("installed", True))
            _stub.describe_active_credential = lambda config=None, timeout_seconds=10.0: _entra.get("info") or {"ok": True, "env_sources": []}
            def _build(config=None):
                if not _entra.get("token_ok", True): raise RuntimeError("no token")
                return object()
            _stub.build_token_provider = _build
            sys.modules[_entra_key] = _stub
        def _load_section():
            cfg = _cp.deepcopy(d.get("load_cfg") or {})
            model = cfg.get("model")
            if not isinstance(model, dict):
                model = {"default": model} if model else {}
                cfg["model"] = model
            return cfg, model
        patch(AF, "_load_config_model_section", _load_section)
        def _commit(cfg):
            events.append(["commit", _cp.deepcopy(cfg.get("model"))])
        patch(AF, "_commit_model_config", _commit)
        def _clear(model, **k):
            events.append(["clear_creds", bool(k.get("clear_api_mode"))])
        patch(AF, "clear_model_endpoint_credentials", _clear)
        try:
            self._fn(_cp.deepcopy(d.get("config") or {}), current_model=d.get("current_model", ""))
        finally:
            _restore(saved)
            if _old_mod is None: sys.modules.pop(_entra_key, None)
            else: sys.modules[_entra_key] = _old_mod
        return {"events": events}
    def norm(self, c, result):
        c.valstr(_j.dumps(result, separators=(",", ":"), ensure_ascii=False))
_t = _Twin(); trace = _t.trace; run = _t.run
