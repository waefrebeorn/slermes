"""twin for hermes_cli/web_routers/files.py:_fs_find_git_root -- rewired 2026-12-13; the harness was a gap sentinel."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/web_routers/files.py"
    PY_FN = "_fs_find_git_root"
    C_FN = "fs_find_git_root"

    def norm(self, c, result):
        c.valstr("" if result is None else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
