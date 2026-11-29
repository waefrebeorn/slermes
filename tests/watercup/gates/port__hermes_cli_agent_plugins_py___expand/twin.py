"""twin for hermes_cli/agent_plugins.py:_expand.

Reference: _expand(value, plugin_root: Path, data_root: Path) -> str, replacing ${PLUGIN_ROOT} and
${PLUGIN_DATA}. The receiver roots are Paths, so on this host str(Path("C:/g/plug")) renders with
BACKSLASHES while the C tree joins with "/" throughout (documented contract). Both sides are therefore
compared in forward-slash form, and the fixtures only use forward-slash roots.
"""
from pathlib import Path
from watercup_twin_runtime import TwinBase


def _split(inp):
    parts = inp.split("|")
    if len(parts) != 3:
        raise ValueError("fixture needs value|root|data: %r" % (inp,))
    return parts


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/agent_plugins.py"
    PY_FN = "_expand"
    C_FN = "ap_expand"

    def call(self, inp, args, idx):
        value, root, data = _split(inp)
        return self._fn(value, Path(root), Path(data))

    def norm(self, c, result):
        c.valstr(str(result).replace("\\", "/"))


_t = _Twin()
trace = _t.trace
run = _t.run
