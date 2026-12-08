"""twin for gateway/relay/__init__.py:_resolve_relay_identity_token."""
import io
import json
import logging
import os
import queue
import re
import sqlite3
import sys
import tempfile
import threading
import time
import types
from datetime import datetime, timedelta, timezone, UTC
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "gateway/relay/__init__.py"
    PY_FN = "_resolve_relay_identity_token"
    C_FN = "_resolve_relay_identity_token"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            def _saveenv(keys):
                return {k: os.environ.get(k) for k in keys}
            def _restenv(saved):
                for _k, _v in saved.items():
                    if _v is None:
                        os.environ.pop(_k, None)
                    else:
                        os.environ[_k] = _v
            import urllib.request as _urllibreq
            mod = self._mod
            keys = ["GATEWAY_RELAY_IDP_TOKEN_URL", "GATEWAY_RELAY_IDP_CLIENT_ID", "GATEWAY_RELAY_IDP_CLIENT_SECRET", "GATEWAY_RELAY_IDP_SCOPE"]
            saved_env = _saveenv(keys)
            orig_gw = mod._gateway_cfg
            orig_urlopen = _urllibreq.urlopen
            saved_auth = sys.modules.get("hermes_cli.auth")
            try:
                os.environ["GATEWAY_RELAY_IDP_TOKEN_URL"] = "http://127.0.0.1:9/token"
                for _k in keys[1:]:
                    os.environ.pop(_k, None)
                class _Resp:
                    def read(self):
                        return b"aaa.bbb.ccc"
                    def __enter__(self):
                        return self
                    def __exit__(self, *a):
                        return False
                _urllibreq.urlopen = lambda req, timeout=None: _Resp()
                ambient = mod._resolve_relay_identity_token()
                os.environ["GATEWAY_RELAY_IDP_CLIENT_ID"] = "cid"
                err = "none"
                try:
                    mod._resolve_relay_identity_token()
                except RuntimeError:
                    err = "RuntimeError"
                for _k in keys:
                    os.environ.pop(_k, None)
                mod._gateway_cfg = lambda: {}
                fake_auth = types.ModuleType("hermes_cli.auth")
                fake_auth.resolve_nous_access_token = lambda: "nous-tok"
                sys.modules["hermes_cli.auth"] = fake_auth
                nous = mod._resolve_relay_identity_token()
                return "%s:%s:%s" % (ambient, err, nous)
            finally:
                _urllibreq.urlopen = orig_urlopen
                mod._gateway_cfg = orig_gw
                if saved_auth is None:
                    sys.modules.pop("hermes_cli.auth", None)
                else:
                    sys.modules["hermes_cli.auth"] = saved_auth
                _restenv(saved_env)
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
