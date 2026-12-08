"""twin: _model_flow_minimax_oauth."""
import json as _j, types as _types
from watercup_twin_runtime import TwinBase
def _mkpatch(saved):
    def patch(mod, name, fn):
        saved.append((mod, name, getattr(mod, name, None)))
        setattr(mod, name, fn)
    return patch
def _restore(saved):
    for mod, name, old in reversed(saved): setattr(mod, name, old)
class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/model_setup_flows.py"; PY_FN = "_model_flow_minimax_oauth"
    C_FN = "msf_model_flow_minimax_oauth"
    def call(self, inp, inputs, idx=0):
        d = _j.loads(inp)
        events = []
        saved = []
        patch = _mkpatch(saved)
        import hermes_cli.auth as A, hermes_cli.models as M, hermes_cli.model_setup_flows as F
        patch(A, "get_provider_auth_state", lambda pid: ({"access_token": d.get("state_token")} if d.get("state_token") else {}))
        def _login(*a, **k):
            events.append(["login", "minimax-oauth"])
            if not d.get("login_ok", True): raise SystemExit(1)
        patch(A, "_login_minimax_oauth", _login)
        def _resolve(**k):
            if not d.get("creds_ok", True): raise A.AuthError("expired")
            return {"base_url": d.get("creds_base")}
        patch(A, "resolve_minimax_oauth_runtime_credentials", _resolve)
        patch(A, "format_auth_error", lambda e: "err")
        def _note(kind):
            events.append(["note_failure", kind])
        patch(F, "_note_setup_failure", _note)
        _pm = M._PROVIDER_MODELS
        _pm_saved = dict(_pm)
        _pm["minimax-oauth"] = d.get("models") or []
        def _prompt(models=None, current_model="", **k):
            events.append(["prompt", d.get("selected")])
            return d.get("selected")
        patch(A, "_prompt_model_selection", _prompt)
        def _activate(selected, provider_id, base_url, done=None, no_change="No change."):
            if not selected: events.append(["activate_none", provider_id])
            else: events.append(["activate", provider_id, selected, base_url])
        patch(F, "_activate_provider_model", _activate)
        try:
            self._fn({}, current_model=d.get("current_model", ""), args=_types.SimpleNamespace(region=d.get("region"), no_browser=bool(d.get("no_browser")), timeout=d.get("timeout")))
        finally:
            _restore(saved)
            _pm.clear(); _pm.update(_pm_saved)
        return {"events": events}
    def norm(self, c, result):
        c.valstr(_j.dumps(result, separators=(",", ":"), ensure_ascii=False))
_t = _Twin(); trace = _t.trace; run = _t.run
