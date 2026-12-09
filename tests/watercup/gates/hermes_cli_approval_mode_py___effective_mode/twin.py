'''twin for tools/approval_context.py:_get_approval_mode (seams patched).'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "tools/approval_context.py"
    PY_FN = "_get_approval_mode"
    C_FN = "hcm_effective_mode_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        import types as _types
        fx = _json.loads(inp)
        mod = _sys.modules.get("tools.approval_context")
        orig_cfg = getattr(mod, "_get_approval_config", None)
        if orig_cfg is not None:
            mod._get_approval_config = lambda: {"mode": fx.get("config_mode")}
        polmod = None
        orig_pol = orig_routed = None
        try:
            import importlib as _il
            polmod = _il.import_module("gateway.hosted_room_execution_policy")
        except Exception:
            polmod = None
        if polmod is not None:
            orig_pol = getattr(polmod, "current_room_execution_policy", None)
            orig_routed = getattr(polmod, "profile_routed", None)
            room = fx.get("room")
            routed = bool(fx.get("routed"))
            if room is None:
                polmod.current_room_execution_policy = lambda: None
            else:
                pol = _types.SimpleNamespace(approval_mode=room)
                polmod.current_room_execution_policy = lambda pol=pol: pol
            polmod.profile_routed = lambda routed=routed: routed
        try:
            return mod._get_approval_mode()
        finally:
            if orig_cfg is not None:
                mod._get_approval_config = orig_cfg
            if polmod is not None:
                if orig_pol is not None:
                    polmod.current_room_execution_policy = orig_pol
                if orig_routed is not None:
                    polmod.profile_routed = orig_routed

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
