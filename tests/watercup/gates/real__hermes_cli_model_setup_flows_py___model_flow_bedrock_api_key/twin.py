"""twin for _model_flow_bedrock_api_key (hermes_cli/model_setup_flows_bedrock.py)."""
import copy as _cp
import json as _j
from watercup_twin_runtime import TwinBase

BEARER = "AWS_BEARER_TOKEN_BEDROCK"
PROVIDER = "bedrock-mantle"


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/model_setup_flows_bedrock.py"
    PY_FN = "_model_flow_bedrock_api_key"
    C_FN = "msf_model_flow_bedrock_api_key"

    def call(self, inp, inputs, idx=0):
        import hermes_cli.model_setup_flows_common as C
        import hermes_cli.model_setup_flows_bedrock as B
        import hermes_cli.auth as A
        import hermes_cli.config as CFG
        import hermes_cli.env_loader as EL
        import hermes_cli.models as M
        d = _j.loads(inp)
        cfg0 = _cp.deepcopy(d.get("cfg0") or {})
        events = []
        applied = []

        def _resolve(provider_id, pconfig):
            events.append(["resolve_secret", provider_id, getattr(pconfig, "id", None)])
            return (d.get("existing_key") or "", d.get("existing_source") or "")

        def _ask(prompt, *a, **k):
            events.append(["ask"])
            return d.get("ask")

        def _save_env(name, value):
            events.append(["save_env", name, value])

        def _pick(model_list, prompt, *a, **k):
            events.append(["pick", k.get("current_model", ""), len(model_list)])
            return d.get("selection")

        def _persist_model(selected, provider, **kw):
            finish = kw.get("finish")
            if finish:
                finish(cfg0, selected)
            events.append(["persist", selected, provider, 1 if kw.get("drop_base_url") else 0, 1 if kw.get("drop_api_mode") else 0])
            applied.append(True)
            return {"provider": provider, "model": selected}

        _patch = {
            (A, "_resolve_api_key_provider_secret"): _resolve,
            (CFG, "save_env_value"): _save_env,
            (M, "_PROVIDER_MODELS"): {"bedrock": ["m%d" % i for i in range(d.get("model_count", 1))]},
            (B, "_ask"): _ask,
            (B, "_pick_model_or_prompt"): _pick,
            (C, "_persist_model"): _persist_model,
        }
        saved = {k: getattr(k[0], k[1], None) for k in _patch}
        for (mod, name), fn in _patch.items():
            setattr(mod, name, fn)
        saved_suffix = getattr(EL, "format_secret_source_suffix", None)
        EL.format_secret_source_suffix = lambda s: " <%s>" % (s or "")
        try:
            self._fn(cfg0, d.get("region") or "", d.get("current_model") or "")
        finally:
            for (mod, name), old in saved.items():
                if old is None:
                    try: delattr(mod, name)
                    except Exception: pass
                else: setattr(mod, name, old)
            if saved_suffix is not None: EL.format_secret_source_suffix = saved_suffix

        result = cfg0 if applied else None
        return {"events": events, "result": result}

    def norm(self, c, result):
        c.valstr(_j.dumps(result, separators=(",", ":"), ensure_ascii=False))


_t = _Twin()
trace = _t.trace
run = _t.run
