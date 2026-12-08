"""twin: _model_flow_bedrock."""
import copy as _cp, json as _j, sys
from watercup_twin_runtime import TwinBase
def _mkpatch(saved):
    def patch(mod, name, fn):
        saved.append((mod, name, getattr(mod, name, None)))
        setattr(mod, name, fn)
    return patch
def _restore(saved):
    for mod, name, old in reversed(saved): setattr(mod, name, old)
class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/model_setup_flows_bedrock.py"; PY_FN = "_model_flow_bedrock"
    C_FN = "msf_model_flow_bedrock"
    def call(self, inp, inputs, idx=0):
        d = _j.loads(inp)
        events = []
        saved = []
        patch = _mkpatch(saved)
        asks = list(d.get("asks") or [])
        def _ask_stub(prompt_, **k):
            v = asks.pop(0) if asks else None
            events.append(["ask", v])
            return v
        import agent.bedrock_adapter as BA, hermes_cli.auth as A, hermes_cli.config as Cfg, hermes_cli.models as M, hermes_cli.model_setup_flows_bedrock as BF, hermes_cli.model_setup_flows_common as FC
        _mod_key = "agent.bedrock_adapter"
        _old_mod = sys.modules.get(_mod_key)
        if not d.get("adapter_ok", True):
            sys.modules[_mod_key] = None
        else:
            patch(BA, "has_aws_credentials", lambda *a, **k: bool(d.get("has_creds")))
            patch(BA, "resolve_aws_auth_env_var", lambda *a, **k: d.get("auth_var"))
            patch(BA, "resolve_bedrock_region", lambda *a, **k: d.get("current_region", ""))
            patch(BA, "discover_bedrock_models", lambda region: d.get("live_models"))
        patch(BF, "_ask", _ask_stub)
        patch(FC, "_ask", _ask_stub)
        def _note(kind):
            events.append(["note_failure", kind])
        patch(BF, "_note_setup_failure", _note)
        def _prompt(models=None, **k):
            events.append(["prompt", d.get("selected")])
            return d.get("selected")
        patch(A, "_prompt_model_selection", _prompt)
        def _resolve_secret(pid, pconfig):
            return (d.get("key_existing") or "", d.get("key_source") or "")
        patch(A, "_resolve_api_key_provider_secret", _resolve_secret)
        def _save_env(k, v):
            events.append(["save_env", k, v])
        patch(Cfg, "save_env_value", _save_env)
        _pm = M._PROVIDER_MODELS
        _pm_saved = dict(_pm)
        _pm["bedrock"] = d.get("curated_models") or []
        def _finish(selected, provider, done=None, no_change="No change.", **kw):
            if not selected:
                events.append(["finish_none", provider])
                return None
            events.append(["finish", provider, selected, kw.get("base_url"), kw.get("api_mode"), bool(kw.get("drop_base_url")), bool(kw.get("drop_api_mode"))])
            if kw.get("finish") is not None:
                cfg = _cp.deepcopy(d.get("cfg") or {})
                kw["finish"](cfg, selected)
                events.append(["cfg", cfg])
            return {}
        patch(BF, "_finish_model", _finish)
        try:
            self._fn(_cp.deepcopy(d.get("cfg") or {}), current_model=d.get("current_model", ""))
        except (KeyboardInterrupt, EOFError):
            events.append(["__eof__"])
        finally:
            _restore(saved)
            if not d.get("adapter_ok", True):
                if _old_mod is None: sys.modules.pop(_mod_key, None)
                else: sys.modules[_mod_key] = _old_mod
            _pm.clear(); _pm.update(_pm_saved)
        return {"events": events}
    def norm(self, c, result):
        c.valstr(_j.dumps(result, separators=(",", ":"), ensure_ascii=False))
_t = _Twin(); trace = _t.trace; run = _t.run
