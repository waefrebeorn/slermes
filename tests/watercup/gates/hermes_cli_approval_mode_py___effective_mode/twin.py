"""twin for hermes_cli/approval_mode.py::_effective_mode (-> approval.context._get_approval_mode).

WAS: PY_MODULE tools/approval_context.py, which is a generated shim that forwards to approval.context and
never regains the private _get_approval_mode attribute in sys.modules -> AttributeError on every input
(GATE DEFECT, one flat cup). _effective_mode() does `from approval.context import _get_approval_mode` inside
the call, so patching the seams on the REAL module is what the function reads.
"""
import importlib
import json as _json
import types as _types

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "approval/context.py"
    PY_FN = "_get_approval_mode"
    C_FN = "hcm_effective_mode_json"

    def call(self, inp, inputs, idx=0):
        fx = _json.loads(inp)
        mod = self._mod
        orig_cfg = getattr(mod, "_get_approval_config", None)
        mod._get_approval_config = lambda: {"mode": fx.get("config_mode")}
        polmod = None
        orig_pol = orig_routed = None
        try:
            polmod = importlib.import_module("gateway.hosted_room_execution_policy")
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
        c.valstr("" if result is None else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
