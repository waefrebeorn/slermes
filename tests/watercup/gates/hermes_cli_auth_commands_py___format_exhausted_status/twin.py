'''twin for hermes_cli/auth_commands.py:_format_exhausted_status (time patched).'''
import types as _types

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/auth_commands.py"
    PY_FN = "_format_exhausted_status"
    C_FN = "ac_format_exhausted_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.auth_commands")
        e = fx.get("entry") or {}
        entry = _types.SimpleNamespace(
            last_status=e.get("last_status"),
            last_error_reason=e.get("last_error_reason"),
            last_error_code=e.get("last_error_code"),
            last_error_message=e.get("last_error_message"),
            last_error_reset_at=e.get("last_error_reset_at"),
            last_status_at=e.get("last_status_at"),
            failure_reason=e.get("failure_reason"),
            cooldown_kind=e.get("cooldown_kind"),
            transient_strikes=e.get("transient_strikes"),
        )
        orig_time = getattr(mod, "time", None)
        now = fx.get("now") or 0.0
        fake_time = _types.SimpleNamespace(time=lambda: now)
        if orig_time is not None:
            mod.time = fake_time
        try:
            return mod._format_exhausted_status(entry)
        finally:
            if orig_time is not None:
                mod.time = orig_time

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
