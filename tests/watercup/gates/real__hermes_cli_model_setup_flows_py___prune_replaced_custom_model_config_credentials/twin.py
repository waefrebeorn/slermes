"""twin for hermes_cli/model_setup_flows.py:_prune_replaced_custom_model_config_credentials (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/model_setup_flows_common.py"
    PY_FN = "_prune_replaced_custom_model_config_credentials"
    C_FN = "msf_prune_replaced_custom"

    def call(self, inp, inputs, idx=0):
        import copy as _cp, json as _j
        d = _j.loads(inp)
        events = []
        saved = []
        def _patch(mod, name, fn):
            saved.append((mod, name, getattr(mod, name, None)))
            setattr(mod, name, fn)
        import agent.credential_pool as CP, hermes_cli.auth as A
        def _candidates(base_url, provider_name=None):
            events.append(["candidates", base_url, provider_name])
            return _cp.deepcopy(d.get("candidates"))
        _patch(CP, "custom_provider_pool_key_candidates", _candidates)
        def _read_pool(*a, **k):
            events.append(["read_pool"])
            return _cp.deepcopy(d.get("pools"))
        _patch(A, "read_credential_pool", _read_pool)
        def _write_pool(key, retained, removed_ids=None):
            events.append(["write_pool", key, _cp.deepcopy(retained), list(removed_ids or [])])
        _patch(A, "write_credential_pool", _write_pool)
        try:
            self._fn(d.get("base_url") or "", provider_name=d.get("provider_name") or "")
        finally:
            for mod, name, old in reversed(saved): setattr(mod, name, old)
        return {"events": events}

    def norm(self, c, result):
        import json as _j
        c.valstr(_j.dumps(result, separators=(",", ":"), ensure_ascii=False))


_t = _Twin()
trace = _t.trace
run = _t.run
