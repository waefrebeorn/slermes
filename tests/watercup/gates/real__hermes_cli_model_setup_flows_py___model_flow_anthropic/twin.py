"""twin: _model_flow_anthropic."""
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
    PY_MODULE = "hermes_cli/model_setup_flows.py"; PY_FN = "_model_flow_anthropic"
    C_FN = "msf_model_flow_anthropic"
    def call(self, inp, inputs, idx=0):
        d = _j.loads(inp)
        events = []
        saved = []
        patch = _mkpatch(saved)
        import agent.anthropic_credentials as AC, hermes_cli.auth as A, hermes_cli.models as M, hermes_cli.model_setup_flows as F, hermes_cli.model_setup_flows_common as FC
        patch(A, "get_anthropic_key", lambda: d.get("existing_key") or "")
        patch(AC, "read_claude_code_credentials", lambda: ({"x": 1} if d.get("cc_present") else None))
        patch(AC, "is_claude_code_token_valid", lambda c: bool(d.get("cc_valid")))
        patch(AC, "_is_oauth_token", lambda k: bool(d.get("is_oauth")))
        def _choice(title):
            events.append(["choice", d.get("choice")])
            return d.get("choice")
        patch(F, "_prompt_auth_credentials_choice", _choice)
        def _auth():
            events.append(["authenticate"])
            return bool(d.get("auth_ok"))
        patch(F, "_anthropic_authenticate", _auth)
        _pm = M._PROVIDER_MODELS
        _pm_saved = dict(_pm)
        _pm["anthropic"] = d.get("models") or []
        def _prompt(models=None, **k):
            events.append(["prompt", d.get("selected")])
            return d.get("selected")
        patch(A, "_prompt_model_selection", _prompt)
        def _ask_stub(prompt_, **k):
            events.append(["ask", d.get("ask_value")])
            return d.get("ask_value")
        patch(FC, "_ask", _ask_stub)
        def _finish(selected, provider, done=None, no_change="No change.", **kw):
            if not selected:
                events.append(["finish_none", provider])
                return None
            events.append(["finish", provider, selected, kw.get("base_url"), kw.get("api_mode"), bool(kw.get("drop_base_url")), bool(kw.get("drop_api_mode"))])
            return None
        patch(F, "_finish_model", _finish)
        try:
            self._fn({}, current_model=d.get("current_model", ""))
        finally:
            _restore(saved)
            _pm.clear(); _pm.update(_pm_saved)
        return {"events": events}
    def norm(self, c, result):
        c.valstr(_j.dumps(result, separators=(",", ":"), ensure_ascii=False))
_t = _Twin(); trace = _t.trace; run = _t.run
