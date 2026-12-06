"""twin for gateway/platforms/weixin.py:_split_table_row (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "plugins/platforms/slack/adapter.py"
    PY_FN = "_split_table_row"
    C_FN = "_split_table_row"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
