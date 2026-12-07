"""twin for gateway/platforms/api_server.py:_session_chat_user_message."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "gateway/platforms/api_server.py"
    PY_FN = "_session_chat_user_message"
    C_FN = "gw_restart_pending_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = (mod._content_has_visible_payload, mod._normalize_multimodal_content, mod._error_response, mod._multimodal_validation_error)
        try:
            mod._content_has_visible_payload = lambda m: bool(fx.get("has_payload"))
            def _norm(m):
                if fx.get("normalize_raises"):
                    raise ValueError("bad:part")
                return fx.get("normalized")
            mod._normalize_multimodal_content = _norm
            mod._error_response = lambda msg, status, code=None, **kw: "missing_message"
            mod._multimodal_validation_error = lambda exc, param=None: "mmerror:" + str(exc)
            body = {}
            if fx.get("message") is not None:
                body["message"] = fx.get("message")
            if fx.get("input") is not None:
                body["input"] = fx.get("input")
            r, err = self._fn(body)
            return "%s|%s" % (r if r is not None else "none", err if err is not None else "none")
        finally:
            (mod._content_has_visible_payload, mod._normalize_multimodal_content, mod._error_response, mod._multimodal_validation_error) = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
