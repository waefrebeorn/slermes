'''twin for hermes_cli/auth.py:_should_reset_config_provider_on_logout (seams patched).'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/auth.py"
    PY_FN = "_should_reset_config_provider_on_logout"
    C_FN = "auth_should_reset_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.auth")
        reg = getattr(mod, "PROVIDER_REGISTRY", None)
        orig_reg = None
        orig_cfg = getattr(mod, "_get_config_provider", None)
        if isinstance(reg, dict):
            orig_reg = dict(reg)
            reg.clear()
            if fx.get("in_registry"):
                # the registry is a home-aware mapping: its _view() reads row.id and row.name,
                # so a bare object() raised AttributeError inside the lookup
                import types as _t
                reg["openai"] = _t.SimpleNamespace(id="openai", name="openai")
        if orig_cfg is not None:
            mod._get_config_provider = lambda: fx.get("config_provider")
        try:
            r = mod._should_reset_config_provider_on_logout(fx.get("provider_id"))
            return "true" if r else "false"
        finally:
            if isinstance(reg, dict) and orig_reg is not None:
                reg.clear(); reg.update(orig_reg)
            if orig_cfg is not None:
                mod._get_config_provider = orig_cfg

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
