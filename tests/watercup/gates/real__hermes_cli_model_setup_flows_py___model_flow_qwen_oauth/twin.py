"""twin: _model_flow_qwen_oauth."""
import json as _j
from watercup_twin_runtime import TwinBase
def _install(d, events):
    import types as _t
    saved = []
    def patch(mod, name, fn):
        saved.append((mod, name, getattr(mod, name, None)))
        setattr(mod, name, fn)
    def restore():
        for mod, name, old in reversed(saved): setattr(mod, name, old)
    def prompt(models=None, **k):
        events.append(["prompt", d.get("selected")])
        return d.get("selected")
    def activate(selected, provider_id, base_url, done=None, no_change="No change."):
        if not selected: events.append(["activate_none", provider_id])
        else: events.append(["activate", provider_id, selected, base_url])
    def choice_rec(title):
        r = _orig_choice(title)
        events.append(["choice", r])
        return r
    import hermes_cli.auth as A, hermes_cli.models as M, hermes_cli.model_setup_flows as F, hermes_cli.model_setup_flows_common as FC
    patch(A, "_prompt_model_selection", prompt)
    patch(F, "_activate_provider_model", activate)
    patch(FC, "_curses_choice", lambda title, choices, default_idx=0: d.get("curses_idx"))
    def _ask_stub(prompt_, **k):
        return k.get("on_cancel") if d.get("ask") is None else d.get("ask")
    patch(FC, "_ask", _ask_stub)
    patch(FC, "_print_numbered", lambda *a, **k: None)
    _orig_choice = FC._prompt_auth_credentials_choice
    patch(FC, "_prompt_auth_credentials_choice", choice_rec)
    return restore
class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/model_setup_flows.py"; PY_FN = "_model_flow_qwen_oauth"
    C_FN = "msf_model_flow_qwen_oauth"
    def call(self, inp, inputs, idx=0):
        d = _j.loads(inp)
        events = []
        import hermes_cli.auth as A, hermes_cli.models as M
        restore = _install(d, events)
        def patch(mod, name, fn):
            restore.__wrapped__ if False else None
        saved2 = []
        def p2(mod, name, fn):
            saved2.append((mod, name, getattr(mod, name, None))); setattr(mod, name, fn)
        p2(A, "get_qwen_auth_status", lambda: {"logged_in": d.get("logged_in", False), "error": d.get("error"), "auth_file": d.get("auth_file")})
        def _resolve(**k):
            if not d.get("creds_ok", True): raise RuntimeError("no creds")
            return {"api_key": "k", "base_url": "https://portal.qwen.ai/v1"}
        p2(A, "resolve_qwen_runtime_credentials", _resolve)
        def _fetch(*a, **k):
            if not d.get("fetch_ok", True): raise RuntimeError("fetch failed")
            return d.get("fetched")
        p2(M, "fetch_api_models", _fetch)
        try:
            self._fn({}, current_model=d.get("current_model", ""))
        finally:
            restore()
            for mod, name, old in reversed(saved2): setattr(mod, name, old)
        return {"events": events}
    def norm(self, c, result):
        c.valstr(_j.dumps(result, separators=(",", ":"), ensure_ascii=False))
_t = _Twin(); trace = _t.trace; run = _t.run
