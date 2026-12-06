"""twin for cli.py:set_voice_record_key_cache (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/cli_status_bar_mixin.py"
    PY_FN = "set_voice_record_key_cache"
    C_FN = "hcli_set_voice_record_key_cache"

    def norm(self, c, result):
        c.valstr("void")


_t = _Twin()
trace = _t.trace
run = _t.run
