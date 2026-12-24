"""twin for gateway/platforms/base.py:validate_media_delivery_path."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "gateway/platforms/base.py"
    PY_FN = "validate_media_delivery_path"
    C_FN = "*gw_validate_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import tools.context as _tc
        import gateway.media_policy as _mp
        root = Path(tempfile.mkdtemp(prefix="wc_val_"))
        resolved = root / (fx.get("resolved_name") or "f.txt")
        if fx.get("is_file"):
            resolved.parent.mkdir(parents=True, exist_ok=True)
            resolved.write_text("x", encoding="utf-8")
        saved = (_tc.host_feature_enabled, mod._translate_docker_container_media_path, mod._media_delivery_allowed_roots, mod._path_under_denied_prefix, mod._media_delivery_recency_seconds, mod._file_is_recently_produced, _mp.media_delivery_strict)
        try:
            _tc.host_feature_enabled = lambda f: bool(fx.get("enabled"))
            mod._translate_docker_container_media_path = lambda p, session_key="", **kw: Path(fx.get("translated")) if fx.get("translated") else None
            mod._media_delivery_allowed_roots = lambda: [root] if fx.get("under_allowed") else []
            mod._path_under_denied_prefix = lambda p: bool(fx.get("denied"))
            mod._media_delivery_recency_seconds = lambda: 600.0
            mod._file_is_recently_produced = lambda p, w: bool(fx.get("recent"))
            _mp.media_delivery_strict = lambda: bool(fx.get("strict"))
            cand = "" if fx.get("normalized_empty") else str(resolved)
            r = self._fn(cand, fx.get("session_key") or "")
            return "none" if r is None else (fx.get("resolved") or "RESOLVED")
        finally:
            (_tc.host_feature_enabled, mod._translate_docker_container_media_path, mod._media_delivery_allowed_roots, mod._path_under_denied_prefix, mod._media_delivery_recency_seconds, mod._file_is_recently_produced, _mp.media_delivery_strict) = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
