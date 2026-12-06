"""twin for agent/auxiliary_client.py:_resolve_aux_verify."""
import json
import os
import sys
import tempfile
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/auxiliary_client.py"
    PY_FN = "_resolve_aux_verify"
    C_FN = "auxc_resolve_aux_verify_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import hermes_cli.config as _cfg
        import agent.ssl_verify as _ssl
        _tls = {"ssl_ca_cert": fx.get("ca"), "ssl_verify": fx.get("verify")}
        saved_tls = _cfg.get_custom_provider_tls_settings
        saved_ro = _cfg.load_config_readonly
        saved_env = {k: os.environ.get(k) for k in ("SSL_CERT_FILE", "SSL_CERT_DIR")}
        try:
            _cfg.get_custom_provider_tls_settings = lambda url, config=None: dict(_tls)
            _cfg.load_config_readonly = lambda: {}
            for k in saved_env:
                os.environ.pop(k, None)
            if fx.get("cert_env"):
                os.environ["SSL_CERT_FILE"] = fx.get("ca") or "/nonexistent/ca.pem"
            r = self._fn(fx.get("u") or "")
            if r is True:
                return "true"
            if r is False:
                return "false"
            return "ctx"
        finally:
            _cfg.get_custom_provider_tls_settings = saved_tls
            _cfg.load_config_readonly = saved_ro
            for k, v in saved_env.items():
                if v is None:
                    os.environ.pop(k, None)
                else:
                    os.environ[k] = v

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
