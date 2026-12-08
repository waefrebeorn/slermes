"""twin: _model_flow_vertex."""
import copy as _cp, json as _j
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
    PY_MODULE = "hermes_cli/model_setup_flows.py"; PY_FN = "_model_flow_vertex"
    C_FN = "msf_model_flow_vertex"
    def call(self, inp, inputs, idx=0):
        d = _j.loads(inp)
        events = []
        saved = []
        patch = _mkpatch(saved)
        import hermes_cli.auth as A, hermes_cli.config as Cfg, hermes_cli.models as M, hermes_cli.model_setup_flows as F
        def _gev(k, *a, **kw):
            if k == "VERTEX_CREDENTIALS_PATH": return d.get("env_vertex")
            if k == "GOOGLE_APPLICATION_CREDENTIALS": return d.get("env_google")
            return None
        patch(Cfg, "get_env_value", _gev)
        patch(Cfg, "load_config", lambda: {"vertex": _cp.deepcopy(d.get("cfg_vertex") or {})})
        _pm_dict = M._PROVIDER_MODELS
        _pm_saved = dict(_pm_dict)
        _pm_dict["vertex"] = d.get("models") or []
        _asks = [d.get("ask_project"), d.get("ask_region")]
        def _ask_stub(prompt_, **k):
            return _asks.pop(0) if _asks else None
        patch(F, "_ask", _ask_stub)
        patch(A, "_prompt_model_selection", _prompt_stub(events, d))
        patch(F, "_finish_model", _finish_stub(events, d))
        try:
            self._fn({}, current_model=d.get("current_model", ""))
        finally:
            _restore(saved)
            _pm_dict.clear(); _pm_dict.update(_pm_saved)
        return {"events": events}
    def norm(self, c, result):
        c.valstr(_j.dumps(result, separators=(",", ":"), ensure_ascii=False))
_t = _Twin(); trace = _t.trace; run = _t.run
