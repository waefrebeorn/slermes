"""twin for agent/auxiliary_client.py:_load_openai_cls."""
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
    PY_FN = "_load_openai_cls"
    C_FN = "auxc_load_openai_cls_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = mod._OPENAI_CLS_CACHE
        try:
            mod._OPENAI_CLS_CACHE = None
            if not fx.get("import_ok"):
                import sys as _sys
                _saved = _sys.modules.get("openai")
                _sys.modules["openai"] = None
                try:
                    self._fn()
                    return "OpenAI"
                except Exception:
                    return "raise"
                finally:
                    if _saved is None:
                        _sys.modules.pop("openai", None)
                    else:
                        _sys.modules["openai"] = _saved
            r = self._fn()
            return r.__name__
        finally:
            mod._OPENAI_CLS_CACHE = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
