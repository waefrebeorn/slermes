"""twin for agent/auxiliary_client.py:_anthropic_aux_stream_event_hook."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/auxiliary_client.py"
    PY_FN = "_anthropic_aux_stream_event_hook"
    C_FN = "*auxc_anthropic_event_hook_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_deadline = getattr(mod._aux_stream_deadline, "value", None)
        saved_has = hasattr(mod._aux_stream_deadline, "value")
        saved_content = mod._anthropic_event_has_content
        saved_cancel = mod._aux_interrupt_cancel_requested
        saved_progress = mod._notify_aux_provider_response
        saved_timing = mod._notify_aux_timing_response
        noted = []
        try:
            import time as _t
            if fx.get("past_deadline"):
                mod._aux_stream_deadline.value = _t.monotonic() - 1000.0
            else:
                try:
                    del mod._aux_stream_deadline.value
                except AttributeError:
                    pass
            mod._anthropic_event_has_content = lambda ev: bool(fx.get("content"))
            mod._aux_interrupt_cancel_requested = lambda: bool(fx.get("cancel"))
            mod._notify_aux_provider_response = lambda: noted.append("progress")
            mod._notify_aux_timing_response = lambda: noted.append("timing")
            hook = self._fn()
            try:
                hook(object())
                return noted[0] if noted else "none"
            except BaseException as exc:
                if "cancel" in type(exc).__name__.lower() or "cancel" in str(exc).lower():
                    return "cancel"
                return "timeout"
        finally:
            mod._anthropic_event_has_content = saved_content
            mod._aux_interrupt_cancel_requested = saved_cancel
            mod._notify_aux_provider_response = saved_progress
            mod._notify_aux_timing_response = saved_timing
            if saved_has:
                mod._aux_stream_deadline.value = saved_deadline
            else:
                try:
                    del mod._aux_stream_deadline.value
                except AttributeError:
                    pass

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
