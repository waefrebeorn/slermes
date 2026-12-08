"""twin: _model_flow_stepfun."""
import json as _j
from watercup_twin_runtime import TwinBase
def _mkpatch(saved):
    def patch(mod, name, fn):
        saved.append((mod, name, getattr(mod, name, None)))
        setattr(mod, name, fn)
    return patch
def _restore(saved):
    for mod, name, old in reversed(saved): setattr(mod, name, old)
def _finish_stub(events, d):
    def _finish(selected, provider, done=None, no_change="No change.", **kw):
        if not selected:
            events.append(["finish_none", provider])
            return None
        events.append(["finish", provider, selected, kw.get("base_url"), kw.get("api_mode"), bool(kw.get("drop_base_url")), bool(kw.get("drop_api_mode"))])
        if kw.get("finish") is not None:
            cfg = {"vertex": dict(d.get("cfg_vertex") or {})}
            kw["finish"](cfg, selected)
            events.append(["cfg_vertex", cfg.get("vertex")])
        return d.get("model_section")
    return _finish
def _prompt_stub(events, d):
    def _prompt(models=None, **k):
        events.append(["prompt", d.get("selected")])
        return d.get("selected")
    return _prompt
def _ensure_stub(events, d):
    def _ensure(pid, pconfig, missing_hint=()):
        events.append(["ensure_key", d.get("existing_key"), d.get("resolved_key"), bool(d.get("abort"))])
        return (d.get("existing_key"), d.get("resolved_key"), bool(d.get("abort")))
    return _ensure
class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/model_setup_flows.py"; PY_FN = "_model_flow_stepfun"
    C_FN = "msf_model_flow_stepfun"
    def call(self, inp, inputs, idx=0):
        d = _j.loads(inp)
        events = []
        saved = []
        patch = _mkpatch(saved)
        import hermes_cli.auth as A, hermes_cli.config as Cfg, hermes_cli.main_provider_setup as MPS, hermes_cli.models as M, hermes_cli.model_setup_flows as F, hermes_cli.model_setup_flows_common as FC
        patch(F, "_ensure_flow_api_key", _ensure_stub(events, d))
        patch(F, "_env_base_url", lambda env: d.get("env_base") or "")
        patch(MPS, "_prompt_provider_choice", lambda choices, default=None, title="": d.get("region_idx"))
        def _save_env(k, v):
            events.append(["save_env", k, v])
        patch(Cfg, "save_env_value", _save_env)
        patch(M, "provider_model_ids", lambda pid: d.get("provider_models") or [])
        patch(M, "fetch_api_models", lambda *a, **k: d.get("fetched_models") or [])
        patch(A, "_prompt_model_selection", _prompt_stub(events, d))
        def _ask_stub(prompt_, **k):
            events.append(["ask", d.get("ask_value")])
            return d.get("ask_value")
        patch(FC, "_ask", _ask_stub)
        patch(F, "_finish_model", _finish_stub(events, d))
        cfg = {"model": dict(d.get("config_model") or {})}
        try:
            self._fn(cfg, current_model=d.get("current_model", ""))
        finally:
            _restore(saved)
        return {"events": events, "config_model": cfg.get("model")}
    def norm(self, c, result):
        c.valstr(_j.dumps(result, separators=(",", ":"), ensure_ascii=False))
_t = _Twin(); trace = _t.trace; run = _t.run
