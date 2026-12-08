"""twin for hermes_cli/model_setup_flows.py:_existing_api_key_for_model_flow (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/model_setup_flows_common.py"
    PY_FN = "_existing_api_key_for_model_flow"
    C_FN = "msf_existing_api_key_for_model_flow"

    def call(self, inp, inputs, idx=0):
        import json as _j
        from types import SimpleNamespace
        d = _j.loads(inp)
        events = []
        pcfg = d.get("pconfig")
        pconfig = SimpleNamespace(**pcfg) if isinstance(pcfg, dict) else None
        sec = d.get("secret") or {}
        import hermes_cli.auth as A
        _saved = A._resolve_api_key_provider_secret
        def _resolve(provider_id, pconfig):
            events.append(["resolve_secret", provider_id, getattr(pconfig, "id", None)])
            return (sec.get("key") or "", sec.get("source") or "")
        A._resolve_api_key_provider_secret = _resolve
        try:
            res = self._fn(d.get("provider_id") or "", pconfig)
        finally:
            A._resolve_api_key_provider_secret = _saved
        return {"events": events, "result": list(res)}

    def norm(self, c, result):
        import json as _j
        c.valstr(_j.dumps(result, separators=(",", ":"), ensure_ascii=False))


_t = _Twin()
trace = _t.trace
run = _t.run
