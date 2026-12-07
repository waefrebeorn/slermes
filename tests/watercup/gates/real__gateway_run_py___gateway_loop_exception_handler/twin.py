"""twin for gateway/run.py:_gateway_loop_exception_handler."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "gateway/run.py"
    PY_FN = "_gateway_loop_exception_handler"
    C_FN = "gw_loop_exc_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        calls = []
        class _Loop:
            def default_exception_handler(self, context):
                calls.append(context)
        cls = type(fx.get("class_name") or "ValueError", (Exception,), {})
        exc = cls("boom")
        ctx = {"exception": exc}
        if fx.get("task_name") is not None:
            ctx["task"] = types.SimpleNamespace(get_name=lambda: fx.get("task_name"))
        self._fn(_Loop(), ctx)
        if calls:
            return "default"
        name = fx.get("task_name") or "<unknown task>"
        return "swallowed:%s" % name

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
