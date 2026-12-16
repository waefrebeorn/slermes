"""twin for cli.py:_consume_pending_resume_selection (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/cli_session_mixin.py"
    PY_FN = "_consume_pending_resume_selection"
    C_FN = "hcli_consume_pending_resume_selection"

    def call(self, inp, inputs, idx=0):
        # Upstream tools.connectors.data_use / tools.todo_tool are missing names the
        # import chain expects; inject noops so the LIVE import resolves (mirrors aux twins).
        import importlib
        from contextlib import contextmanager as _cm
        @_cm
        def _noop_cm(*a, **k):
            yield
        for _mod, _nms in (("tools.connectors.data_use", ("bind_session_data_use", "session_data_use")),
                          ("tools.todo_tool", ("TODO_INJECTION_FOOTER",))):
            try:
                m = importlib.import_module(_mod)
                for _nm in _nms:
                    if not hasattr(m, _nm):
                        setattr(m, _nm, _noop_cm)
            except Exception:
                pass
        return super().call(inp, inputs, idx)

    def norm(self, c, result):
        c.valstr(str(int(result)) if isinstance(result, (int, bool)) and not isinstance(result, str) else ("0" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
