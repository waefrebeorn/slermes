"""twin for hermes_cli/web_server.py:_memory_provider_schema_options (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/web_server_config.py"
    PY_FN = "_memory_provider_schema_options"
    C_FN = "_memory_provider_schema_options"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
