"""twin for hermes_cli/clipboard.py:is_remote_shell_session.

Fixture names select env vars; LIVE takes the env dict explicitly.
Empty string counts as unset on both sides.
"""
from watercup_twin_runtime import TwinBase

_ENVS = {
    "none": {},
    "conn": {"SSH_CONNECTION": "1.2.3.4 1 5.6.7.8 22"},
    "tty": {"SSH_TTY": "/dev/pts/3"},
    "client": {"SSH_CLIENT": "1.2.3.4 1 22"},
    "empty-conn": {"SSH_CONNECTION": ""},
    "all": {"SSH_CONNECTION": "1.2.3.4 1 5.6.7.8 22", "SSH_TTY": "/dev/pts/3", "SSH_CLIENT": "1.2.3.4 1 22"},
}


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/clipboard.py"
    PY_FN = "is_remote_shell_session"
    C_FN = "clipboard_is_remote_shell_session"

    def call(self, inp, inputs, idx=0):
        return self._fn(dict(_ENVS[inp.strip()]))

    def norm(self, c, result):
        c.valstr("1" if result else "0")


_t = _Twin()
trace = _t.trace
run = _t.run
