"""twin for acp_adapter/entry.py:main (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "acp_adapter/entry.py"
    PY_FN = "main"
    C_FN = "acpe_main"
    NORM_NONE = True

    def call(self, inp, inputs, idx=0):
        # main(argv) takes an argv LIST; the shared walker would
        # hand it the raw string. Only the --version arm is
        # measurable in the sandbox (serve/check/setup import
        # the ACP stack); stdout is captured so _print_version
        # cannot corrupt the twin protocol stream.
        import contextlib
        import io as _io
        with contextlib.redirect_stdout(_io.StringIO()):
            return self._fn([inp])

    def norm(self, c, result):
        c.valstr(str(int(result)) if isinstance(result, (int, bool)) and not isinstance(result, str) else ("0" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
