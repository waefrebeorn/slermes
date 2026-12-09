'''twin for hermes_cli/commands.py:is_interrupt_then_dispatch.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/commands.py"
    PY_FN = "is_interrupt_then_dispatch"
    C_FN = "cmd_is_interrupt_then_dispatch_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.commands")
        import types as _types
        orig = getattr(mod, "resolve_command", None)
        policies = fx.get("policies") or {}
        def _resolve(name):
            pol = policies.get(mod.normalize_command_name(name)) if name else None
            return _types.SimpleNamespace(busy_policy=pol) if pol is not None else None
        if orig is not None:
            mod.resolve_command = _resolve
        try:
            return "true" if mod.is_interrupt_then_dispatch(fx.get("name")) else "false"
        finally:
            if orig is not None:
                mod.resolve_command = orig

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
