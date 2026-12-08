"""twin: _model_flow_custom."""
import copy as _cp, json as _j
from watercup_twin_runtime import TwinBase
def _mkpatch(saved):
    def patch(mod, name, fn):
        saved.append((mod, name, getattr(mod, name, None)))
        setattr(mod, name, fn)
    return patch
def _restore(saved):
    for mod, name, old in reversed(saved): setattr(mod, name, old)
class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/model_setup_flows_custom.py"; PY_FN = "_model_flow_custom"
    C_FN = "msf_model_flow_custom"
    def call(self, inp, inputs, idx=0):
        d = _j.loads(inp)
        events = []
        saved = []
        patch = _mkpatch(saved)
        import builtins
        import hermes_cli.auth as A, hermes_cli.config as Cfg, hermes_cli.config_secret_refs as CSR, hermes_cli.main_provider_setup as MPS, hermes_cli.models as M, hermes_cli.secret_prompt as SP, hermes_cli.model_setup_flows_custom as CU, hermes_cli.cli_output as CO
        _lines = list(d.get("lines") or [])
        _inputs = list(d.get("inputs") or [])
        _masked_q = list(d.get("masked_values") or [])
        def _line_input(prompt="", **k):
            v = _lines.pop(0) if _lines else ""
            events.append(["line", v])
            return v
        patch(CO, "line_input", _line_input)
        patch(CU, "line_input", _line_input)
        def _masked(prompt="", **k):
            v = _masked_q.pop(0) if _masked_q else ""
            events.append(["masked", v])
            if d.get("masked_eof") and len(_masked) == 0 and v == (d.get("masked_values") or [None])[-1] and len(d.get("masked_values") or []) > 1:
                raise EOFError()
            return v
        patch(SP, "masked_secret_prompt", _masked)
        def _builtin_input(prompt=""):
            v = _inputs.pop(0) if _inputs else ""
            events.append(["input", v])
            if d.get("input_eof"): raise EOFError()
            return v
        patch(builtins, "input", _builtin_input)
        def _ask_stub(prompt_, **k):
            v = d.get("ask_add_v1") if d.get("ask_add_v1") is not None else k.get("on_cancel")
            events.append(["ask", v])
            return v
        patch(CU, "_ask", _ask_stub)
        patch(Cfg, "get_env_value", lambda k, *a, **kw: d.get("env_url") if k == "OPENAI_BASE_URL" else (d.get("env_key") if k == "OPENAI_API_KEY" else None))
        patch(M, "probe_api_models", lambda *a, **k: _cp.deepcopy(d.get("probe") or {}))
        def _api_mode(url, current_api_mode=""):
            events.append(["api_mode", d.get("api_mode")])
            return d.get("api_mode")
        patch(MPS, "_prompt_custom_api_mode_selection", _api_mode)
        def _save_custom(base_url, api_key="", model="", context_length=None, name=None, api_mode=None, key_env=""):
            events.append(["save_custom", base_url, api_key, model, context_length, name, api_mode, key_env])
        patch(MPS, "_save_custom_provider", _save_custom)
        def _save_choice(name):
            events.append(["save_choice", name])
        patch(A, "_save_model_choice", _save_choice)
        def _deactivate():
            events.append(["deactivate"])
        patch(A, "deactivate_provider", _deactivate)
        def _load_section():
            cfg = _cp.deepcopy(d.get("load_cfg") or {})
            model = cfg.get("model")
            if not isinstance(model, dict):
                model = {"default": model} if model else {}
                cfg["model"] = model
            return cfg, model
        patch(CU, "_load_config_model_section", _load_section)
        def _commit(cfg):
            events.append(["commit", _cp.deepcopy(cfg.get("model"))])
        patch(CU, "_commit_model_config", _commit)
        patch(Cfg, "read_raw_config", lambda: {})
        patch(CSR, "known_endpoint_key_env", lambda cfg, url: d.get("known_env"))
        patch(CSR, "endpoint_api_key_env", lambda url: d.get("computed_env"))
        patch(CSR, "shared_endpoint_key_envs", lambda cfg, url: list(d.get("shared_envs") or []))
        def _store(env, key, url):
            events.append(["store_secret", env, url])
            if d.get("store_fails"): raise ValueError("store failed")
        patch(CSR, "store_secret", _store)
        def _repoint(cfg, url, old, new):
            events.append(["repoint", old, new])
        patch(CSR, "repoint_endpoint_key_env", _repoint)
        patch(Cfg, "load_config", lambda: _cp.deepcopy(d.get("load_cfg2") or {}))
        def _save_cfg(cfg):
            events.append(["save_config", _cp.deepcopy(cfg)])
        patch(Cfg, "save_config", _save_cfg)
        def _prune(url, provider_name=None):
            events.append(["prune_replaced", url, provider_name])
        patch(CU, "_prune_replaced_custom_model_config_credentials", _prune)
        def _detected(model_name, base_url, api_key=""):
            return None
        import agent.model_metadata as MM
        patch(MM, "get_model_context_length", lambda *a, **k: d.get("detected_ctx"))
        cfg = _cp.deepcopy(d.get("config") or {})
        try:
            self._fn(cfg)
        finally:
            _restore(saved)
        return {"events": events, "config_model": cfg.get("model")}
    def norm(self, c, result):
        c.valstr(_j.dumps(result, separators=(",", ":"), ensure_ascii=False))
_t = _Twin(); trace = _t.trace; run = _t.run
