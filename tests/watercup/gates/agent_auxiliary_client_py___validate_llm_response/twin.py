"""twin for agent/auxiliary_client.py:_validate_llm_response."""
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
    PY_FN = "_validate_llm_response"
    C_FN = "*auxc_validate_llm_response_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        import agent.auxiliary_client as _ac
        saved_rec = _ac.record_aux_usage if hasattr(_ac, "record_aux_usage") else None
        resp = fx.get("response")
        want = types.SimpleNamespace(**resp) if isinstance(resp, dict) else resp
        if isinstance(resp, dict) and "choices" in resp:
            want.choices = [types.SimpleNamespace(message=types.SimpleNamespace(**c.get("message", {})) if isinstance(c, dict) else c) if isinstance(c, dict) else c for c in resp.get("choices") or []]
        try:
            r = self._fn(want, fx.get("task"))
            if hasattr(r, "choices") and r.choices:
                m = r.choices[0].message
                content = getattr(m, "content", None)
                _md = vars(m) if hasattr(m, "__dict__") else {"content": content}
                out = {"choices": [{"message": _md, "finish_reason": getattr(r.choices[0], "finish_reason", "stop")}]}
                return "ok|" + json.dumps(out)
            return "ok|" + json.dumps(r if isinstance(r, dict) else {})
        except RuntimeError as exc:
            msg = str(exc)
            if "returned None" in msg:
                return "raise:none"
            if "error envelope" in msg:
                return "raise:envelope"
            return "raise:invalid"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
