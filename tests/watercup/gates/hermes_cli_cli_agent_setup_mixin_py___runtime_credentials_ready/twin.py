'''twin for hermes_cli/cli_agent_setup_mixin.py:_runtime_credentials_ready (probe patched).'''
import types as _types

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/cli_agent_setup_mixin.py"
    PY_FN = "CLIAgentSetupMixin._runtime_credentials_ready"
    C_FN = "asm_runtime_credentials_ready_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.cli_agent_setup_mixin")
        obj = mod.CLIAgentSetupMixin.__new__(mod.CLIAgentSetupMixin)
        obj.requested_provider = None
        obj._explicit_api_key = None
        obj._explicit_base_url = None
        orig = getattr(mod.CLIAgentSetupMixin, "_probe_runtime_credentials", None)
        exc_seen = []
        def _probe(_self):
            if fx.get("raises"):
                raise RuntimeError("probe boom")
            rt = fx.get("runtime")
            if fx.get("api_key_callable") and isinstance(rt, dict):
                rt = dict(rt)
                rt["api_key"] = (lambda: "tok")
            return (False, None) if rt is None else (True, None)
        # drive the real _probe logic by patching resolve seam instead:
        import hermes_cli.runtime_provider as rp
        orig_resolve = getattr(rp, "resolve_runtime_provider", None)
        orig_deferred = getattr(rp, "deferred_token_mint", None)
        import contextlib as _ctx
        def _resolve(**_kw):
            if fx.get("raises"):
                raise RuntimeError("resolve boom")
            rt = fx.get("runtime")
            if fx.get("api_key_callable") and isinstance(rt, dict):
                rt = dict(rt)
                rt["api_key"] = (lambda: "tok")
            return rt
        if orig_resolve is not None:
            rp.resolve_runtime_provider = _resolve
        if orig_deferred is not None:
            rp.deferred_token_mint = lambda: _ctx.nullcontext()
        try:
            return "true" if obj._runtime_credentials_ready() else "false"
        finally:
            if orig_resolve is not None:
                rp.resolve_runtime_provider = orig_resolve
            if orig_deferred is not None:
                rp.deferred_token_mint = orig_deferred

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
