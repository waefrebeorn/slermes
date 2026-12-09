"""twin for gateway/config.py:GatewayConfig._is_platform_connected."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "gateway/config.py"
    PY_FN = "GatewayConfig._is_platform_connected"
    C_FN = "gcf_is_platform_connected_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        import types as _t
        fx = _json.loads(inp)
        mod = _sys.modules.get("gateway.config")
        cfgobj = mod.GatewayConfig.__new__(mod.GatewayConfig)
        pconf = mod.PlatformConfig.__new__(mod.PlatformConfig)
        sa = object.__setattr__
        sa(pconf, "token", fx.get("token"))
        sa(pconf, "api_key", fx.get("api_key"))
        sa(pconf, "extra", fx.get("extra") or {})
        old = mod._discovered_registry_entry
        state = fx.get("entry_state") or "none"
        if state == "none":
            mod._discovered_registry_entry = lambda p: None
        elif state == "plain":
            mod._discovered_registry_entry = lambda p: _t.SimpleNamespace(
                config_connected_fn=None, is_connected=None, validate_config=None)
        elif state == "check":
            res = bool(fx.get("entry_result"))
            mod._discovered_registry_entry = lambda p: _t.SimpleNamespace(
                config_connected_fn=None, is_connected=(lambda c: res), validate_config=None)
        elif state == "fn":
            res = bool(fx.get("entry_result"))
            mod._discovered_registry_entry = lambda p: _t.SimpleNamespace(
                config_connected_fn=(lambda c: res), is_connected=None, validate_config=None)
        try:
            return "true" if cfgobj._is_platform_connected(mod.Platform(fx.get("platform")), pconf) else "false"
        finally:
            mod._discovered_registry_entry = old

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
