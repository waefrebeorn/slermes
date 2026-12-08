"""twin: _model_flow_moa."""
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
    PY_MODULE = "hermes_cli/model_setup_flows.py"; PY_FN = "_model_flow_moa"
    C_FN = "msf_model_flow_moa"
    def call(self, inp, inputs, idx=0):
        d = _j.loads(inp)
        events = []
        saved = []
        patch = _mkpatch(saved)
        import hermes_cli.auth as A, hermes_cli.model_setup_flows as F
        def _curses(title, choices, default_idx=0):
            events.append(["curses", d.get("curses_idx")])
            return d.get("curses_idx")
        patch(F, "_curses_choice", _curses)
        def _numbered(title, rows, default_idx=0):
            events.append(["rows", list(rows)])
        patch(F, "_print_numbered", _numbered)
        def _ask(prompt_, **k):
            events.append(["ask", d.get("ask_raw")])
            return d.get("ask_raw")
        patch(F, "_ask", _ask)
        def _load_section():
            cfg = _cp.deepcopy(d.get("load_cfg") or {})
            model = cfg.get("model")
            if not isinstance(model, dict):
                model = {"default": model} if model else {}
                cfg["model"] = model
            return cfg, model
        patch(F, "_load_config_model_section", _load_section)
        def _clear(model, **k):
            events.append(["clear_creds"])
        patch(F, "clear_model_endpoint_credentials", _clear)
        def _commit(cfg):
            events.append(["commit", _cp.deepcopy(cfg.get("model"))])
        patch(F, "_commit_model_config", _commit)
        def _save_choice(name):
            events.append(["save_choice", name])
        patch(A, "_save_model_choice", _save_choice)
        try:
            self._fn(_cp.deepcopy(d.get("config") or {}), current_model=d.get("current_model", ""))
        finally:
            _restore(saved)
        return {"events": events}
    def norm(self, c, result):
        c.valstr(_j.dumps(result, separators=(",", ":"), ensure_ascii=False))
_t = _Twin(); trace = _t.trace; run = _t.run
