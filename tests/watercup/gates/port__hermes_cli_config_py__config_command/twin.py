"""twin for hermes_cli/config.py:config_command.

Fixtures are "SUB|HANDLER|RAISE" (SUB "NONE" = None, RAISE "-" = none).
Patches _CONFIG_SUBCOMMANDS with a probe handler (or ConfigWriteError
raiser) and packs "<exit>|<stdout>|<stderr>".
"""
import io
from contextlib import redirect_stdout, redirect_stderr
from types import SimpleNamespace

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/config.py"
    PY_FN = "config_command"
    C_FN = "config_command_dispatch"

    def call(self, inp, inputs, idx=0):
        sub_s, handler_s, raise_s = inp.split("|", 2)
        sub = None if sub_s == "NONE" else sub_s
        from hermes_cli.config_backend import ConfigWriteError
        calls = []

        def _ok(args):
            calls.append(getattr(args, "config_command", None))

        def _raise(args):
            raise ConfigWriteError(raise_s)

        saved = self._mod._CONFIG_SUBCOMMANDS
        if handler_s == "1":
            handler = _raise if raise_s != "-" else _ok
            self._mod._CONFIG_SUBCOMMANDS = {sub: handler}
        else:
            self._mod._CONFIG_SUBCOMMANDS = {}
        args = SimpleNamespace(config_command=sub)
        out_buf, err_buf = io.StringIO(), io.StringIO()
        code = 0
        try:
            with redirect_stdout(out_buf), redirect_stderr(err_buf):
                self._fn(args)
        except SystemExit as e:
            code = e.code if isinstance(e.code, int) else 1
        finally:
            self._mod._CONFIG_SUBCOMMANDS = saved
        return "%d|%s|%s" % (code, out_buf.getvalue(), err_buf.getvalue())

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
