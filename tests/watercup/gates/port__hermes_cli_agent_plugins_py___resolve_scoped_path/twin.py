"""twin for hermes_cli/agent_plugins.py:_resolve_scoped_path.

Both sides render the resolved path in forward-slash form (the tree's C joins with "/"), and fixtures use
non-existent absolute paths under C:/g so Path.resolve(strict=False) is a purely lexical pass.
A ValueError becomes the cup "ERR:<message>", which is what the C returns in its err out-param.
"""
from pathlib import Path
from watercup_twin_runtime import TwinBase


class _Err:
    def __init__(self, msg):
        self.msg = msg


def _split(inp):
    parts = inp.split("|")
    if len(parts) != 3:
        raise ValueError("fixture needs value|root|data: %r" % (inp,))
    return parts


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/agent_plugins.py"
    PY_FN = "_resolve_scoped_path"
    C_FN = "ap_resolve_scoped_path"

    def call(self, inp, args, idx):
        value, root, data = _split(inp)
        try:
            return self._fn(value, Path(root), Path(data))
        except ValueError as exc:
            return _Err(str(exc))

    def norm(self, c, result):
        if isinstance(result, _Err):
            c.valstr("ERR:" + result.msg)
        else:
            c.valstr("OK:" + result.as_posix())


_t = _Twin()
trace = _t.trace
run = _t.run
