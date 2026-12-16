"""twin for cli.py:_print_user_message_preview (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/cli_stream_mixin.py"
    PY_FN = "_print_user_message_preview"
    C_FN = "hcli_print_user_message_preview"

    def call(self, inp, inputs, idx=0):
        # The upstream tools.connectors.data_use is missing bind_session_data_use;
        # inject a noop so the LIVE import chain resolves (mirrors aux-client twins).
        import importlib
        from contextlib import contextmanager as _cm
        @_cm
        def _noop_cm(*a, **k):
            yield
        try:
            du = importlib.import_module("tools.connectors.data_use")
            for _nm in ("bind_session_data_use", "session_data_use"):
                if not hasattr(du, _nm):
                    setattr(du, _nm, _noop_cm)
        except Exception:
            pass
        try:
            tt = importlib.import_module("tools.todo_tool")
            if not hasattr(tt, "TODO_INJECTION_FOOTER"):
                tt.TODO_INJECTION_FOOTER = ""
        except Exception:
            pass
        return super().call(inp, inputs, idx)

    def norm(self, c, result):
        c.valstr("void")


_t = _Twin()
trace = _t.trace
run = _t.run
