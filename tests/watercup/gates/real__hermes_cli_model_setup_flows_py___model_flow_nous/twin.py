"""twin: _model_flow_nous."""
import json as _j
from watercup_twin_runtime import TwinBase
def _mkpatch(saved):
    def patch(mod, name, fn):
        saved.append((mod, name, getattr(mod, name, None)))
        setattr(mod, name, fn)
    return patch
def _restore(saved):
    for mod, name, old in reversed(saved): setattr(mod, name, old)
class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/model_setup_flows.py"; PY_FN = "_model_flow_nous"
    C_FN = "msf_model_flow_nous"
    def call(self, inp, inputs, idx=0):
        d = _j.loads(inp)
        events = []
        saved = []
        patch = _mkpatch(saved)
        import hermes_cli.anon_auth as Anon, hermes_cli.auth as A, hermes_cli.model_picker_usage as MPU, hermes_cli.models as M, hermes_cli.models_pricing as MP, hermes_cli.nous_account as NA, hermes_cli.nous_subscription as NS, hermes_cli.model_setup_flows as F
        patch(A, "get_provider_auth_state", lambda pid: ({"access_token": d.get("access_token"), "portal_base_url": d.get("portal_url", "")} if d.get("access_token") else {}))
        patch(Anon, "guest_without_free_tier", lambda state: bool(d.get("guest_no_free")))
        def _login_nous(*a, **k):
            events.append(["login", "nous"])
            if not d.get("login_ok", True): raise SystemExit(1)
        patch(A, "_login_nous", _login_nous)
        def _gateway(cfg=None, *a, **k):
            events.append(["gateway_offer"])
        patch(NS, "prompt_enable_tool_gateway", _gateway)
        patch(M, "get_curated_nous_model_ids", lambda: d.get("curated_models") or [])
        def _verified():
            if not d.get("creds_verified", True): return None
            return {"base_url": d.get("creds_base", ""), "api_key": d.get("creds_key", "")}
        patch(F, "_nous_verified_credentials", _verified)
        patch(MP, "get_pricing_for_provider", lambda *a, **k: {})
        patch(M, "check_nous_free_tier", lambda **k: bool(d.get("free_tier")))
        def _resolve(**k):
            if not d.get("creds_ok", True): raise RuntimeError("no creds")
            return {"base_url": d.get("creds_base", ""), "api_key": d.get("creds_key", "")}
        patch(A, "resolve_nous_runtime_credentials", _resolve)
        def _catalog(ft, purl, mids, pricing):
            cat = d.get("catalog")
            if not cat: return None
            return (cat.get("models") or [], {}, cat.get("unavailable") or [], "", bool(cat.get("narrowed")))
        patch(F, "_nous_model_catalog", _catalog)
        patch(NA, "nous_policy_notice", lambda **k: None)
        patch(MPU, "nous_picker_usage", lambda **k: None)
        patch(MPU, "large_model_notice", lambda *a, **k: None)
        def _prompt(models=None, **k):
            events.append(["prompt", d.get("selected")])
            return d.get("selected")
        patch(A, "_prompt_model_selection", _prompt)
        def _persist(selected, creds):
            events.append(["persist_nous", selected, (creds or {}).get("base_url", ""), (creds or {}).get("api_key", "")])
            return {}
        patch(F, "_nous_persist_selection", _persist)
        try:
            self._fn({}, current_model=d.get("current_model", ""), args=None)
        finally:
            _restore(saved)
        return {"events": events}
    def norm(self, c, result):
        c.valstr(_j.dumps(result, separators=(",", ":"), ensure_ascii=False))
_t = _Twin(); trace = _t.trace; run = _t.run
