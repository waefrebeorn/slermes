"""twin: _model_flow_named_custom."""
import builtins, copy as _cp, json as _j
from watercup_twin_runtime import TwinBase
def _mkpatch(saved):
    def patch(mod, name, fn):
        saved.append((mod, name, getattr(mod, name, None)))
        setattr(mod, name, fn)
    return patch
def _restore(saved):
    for mod, name, old in reversed(saved): setattr(mod, name, old)
class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/model_setup_flows_custom.py"; PY_FN = "_model_flow_named_custom"
    C_FN = "msf_model_flow_named_custom"
    def call(self, inp, inputs, idx=0):
        d = _j.loads(inp)
        events = []
        saved = []
        patch = _mkpatch(saved)
        import agent.command_token_source as CTS, agent.secret_scope as SS, hermes_cli.auth as A, hermes_cli.config as Cfg, hermes_cli.main_provider_setup as MPS, hermes_cli.model_setup_flows_custom as CU, hermes_cli.model_switch_providers as MSP, hermes_cli.models as M, hermes_cli.models_local as ML
        patch(SS, "get_secret_str", lambda k, default="": d.get("secret_value") or "")
        patch(CTS, "build_command_token_provider", lambda *a, **k: (object() if d.get("has_source") else None))
        patch(CTS, "materialize_probe_api_key", lambda token: d.get("probe_key"))
        patch(M, "_get_ollama_native_headers", lambda base_url, api_key=None: dict(d.get("ollama_headers") or {}))
        patch(ML, "should_use_ollama_native_catalog", lambda *a, **k: bool(d.get("use_native")))
        patch(ML, "fetch_ollama_local_models", lambda *a, **k: d.get("ollama_models"))
        patch(M, "fetch_api_models", lambda *a, **k: d.get("fetch_models"))
        def _save_disc(base_url, live, api_mode=None, headers=None, credential_identity=None):
            events.append(["save_discovered", base_url, len(live) if live else 0, api_mode, credential_identity])
        patch(MSP, "_save_discovered_models_to_config", _save_disc)
        patch(MSP, "_entry_credentials", lambda *a, **k: ("", "", d.get("cred_identity")))
        def _radiolist(title, items, default_idx=0, searchable=False):
            events.append(["radiolist", d.get("radiolist_idx")])
            return d.get("radiolist_idx")
        patch(CU, "_radiolist", _radiolist)
        _oi = builtins.input
        def _input_stub(prompt=""):
            events.append(["input", d.get("input_str")])
            if d.get("input_eof"): raise EOFError()
            return d.get("input_str") or ""
        patch(builtins, "input", _input_stub)
        def _ask_stub(prompt_, **k):
            events.append(["ask", d.get("ask_model")])
            return d.get("ask_model")
        patch(CU, "_ask", _ask_stub)
        def _save_choice(name):
            events.append(["save_choice", name])
        patch(A, "_save_model_choice", _save_choice)
        def _load_section():
            cfg = _cp.deepcopy(d.get("load_cfg") or {})
            model = cfg.get("model")
            if not isinstance(model, dict):
                model = {"default": model} if model else {}
                cfg["model"] = model
            return cfg, model
        patch(CU, "_load_config_model_section", _load_section)
        def _clear(model, **k):
            events.append(["clear_creds", bool(k.get("clear_api_mode"))])
            if k.get("clear_api_key", True):
                for kk in ("api_key", "api", "key_env", "api_key_env"): model.pop(kk, None)
            if k.get("clear_api_mode"): model.pop("api_mode", None)
            if k.get("clear_base_url"): model.pop("base_url", None)
            return model
        patch(Cfg, "clear_model_endpoint_credentials", _clear)
        def _commit(cfg):
            events.append(["commit", _cp.deepcopy(cfg.get("model"))])
        patch(CU, "_commit_model_config", _commit)
        patch(Cfg, "load_config", lambda: _cp.deepcopy(d.get("load_cfg2") or {}))
        def _save_cfg(cfg):
            events.append(["save_config", _cp.deepcopy(cfg)])
        patch(Cfg, "save_config", _save_cfg)
        def _save_custom(base_url, api_key="", model="", context_length=None, name=None, api_mode=None, key_env=""):
            events.append(["save_custom", base_url, api_key, model, api_mode])
        patch(MPS, "_save_custom_provider", _save_custom)
        try:
            self._fn(_cp.deepcopy(d.get("config") or {}), _cp.deepcopy(d.get("provider_info") or {}))
        finally:
            _restore(saved)
        return {"events": events}
    def norm(self, c, result):
        c.valstr(_j.dumps(result, separators=(",", ":"), ensure_ascii=False))
_t = _Twin(); trace = _t.trace; run = _t.run
