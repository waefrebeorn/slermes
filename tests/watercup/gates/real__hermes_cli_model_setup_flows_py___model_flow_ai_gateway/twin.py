"""twin: _model_flow_ai_gateway."""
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
class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/model_setup_flows.py"; PY_FN = "_model_flow_ai_gateway"
    C_FN = "msf_model_flow_ai_gateway"
    def call(self, inp, inputs, idx=0):
        d = _j.loads(inp)
        events = []
        saved = []
        patch = _mkpatch(saved)
        import hermes_cli.auth as A, hermes_cli.config as Cfg, hermes_cli.main_provider_setup as MPS, hermes_cli.models as M, hermes_cli.models_pricing as MP, hermes_cli.model_setup_flows as F
        patch(Cfg, "get_env_value", lambda k, *a, **kw: d.get("existing_key") if k == "AI_GATEWAY_API_KEY" else None)
        def _pak(pconfig, existing_key, provider_id=None, **k):
            events.append(["api_key", d.get("resolved_key"), bool(d.get("abort"))])
            return (d.get("resolved_key"), bool(d.get("abort")))
        patch(MPS, "_prompt_api_key", _pak)
        patch(M, "ai_gateway_model_ids", lambda force_refresh=False: d.get("models") or [])
        patch(MP, "get_pricing_for_provider", lambda *a, **k: {})
        patch(A, "_prompt_model_selection", _prompt_stub(events, d))
        patch(F, "_finish_model", _finish_stub(events, d))
        try:
            self._fn({}, current_model=d.get("current_model", ""))
        finally:
            _restore(saved)
        return {"events": events}
    def norm(self, c, result):
        c.valstr(_j.dumps(result, separators=(",", ":"), ensure_ascii=False))
_t = _Twin(); trace = _t.trace; run = _t.run
