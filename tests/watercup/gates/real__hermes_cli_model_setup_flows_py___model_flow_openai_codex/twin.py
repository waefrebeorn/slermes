"""twin: _model_flow_openai_codex."""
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
    PY_MODULE = "hermes_cli/model_setup_flows.py"; PY_FN = "_model_flow_openai_codex"
    C_FN = "msf_model_flow_openai_codex"
    def call(self, inp, inputs, idx=0):
        d = _j.loads(inp)
        events = []
        state = {"logged_in": bool(d.get("logged_in"))}
        import hermes_cli.auth as A, hermes_cli.codex_models as CM
        restore = _install(d, events)
        saved2 = []
        def p2(mod, name, fn):
            saved2.append((mod, name, getattr(mod, name, None))); setattr(mod, name, fn)
        p2(A, "get_codex_auth_status", lambda: {"logged_in": state["logged_in"], "api_key": d.get("status_key"), "base_url": d.get("status_base")})
        def _login(*a, **k):
            events.append(["login", "openai-codex"] + (["force"] if k.get("force_new_login") else []))
            if not d.get("login_ok", True): raise SystemExit(1)
            state["logged_in"] = bool(d.get("logged_in_after", True))
        p2(A, "_login_openai_codex", _login)
        def _resolve(**k):
            if not d.get("creds_ok", True): raise RuntimeError("no creds")
            return {"api_key": d.get("creds_key"), "base_url": d.get("creds_base")}
        p2(A, "resolve_codex_runtime_credentials", _resolve)
        p2(CM, "get_codex_model_ids", lambda **k: d.get("models") or [])
        try:
            self._fn({}, current_model=d.get("current_model", ""))
        finally:
            restore()
            for mod, name, old in reversed(saved2): setattr(mod, name, old)
        return {"events": events}
    def norm(self, c, result):
        c.valstr(_j.dumps(result, separators=(",", ":"), ensure_ascii=False))
_t = _Twin(); trace = _t.trace; run = _t.run
