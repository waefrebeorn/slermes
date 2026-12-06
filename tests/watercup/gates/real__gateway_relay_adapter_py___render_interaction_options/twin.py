"""twin for gateway/relay/adapter.py:_render_interaction_options (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "gateway/relay/adapter_discord_interaction.py"
    PY_FN = "_render_interaction_options"
    C_FN = "gateway_relay_adapter_u_render_interaction_options"

    def norm(self, c, result):
        c.valstr(str(int(result)) if isinstance(result, (int, bool)) and not isinstance(result, str) else ("0" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
