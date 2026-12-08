"""twin for agent/billing_view.py:build_billing_state."""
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
    PY_MODULE = "agent/billing_view.py"
    PY_FN = "build_billing_state"
    C_FN = "build_billing_state"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            saved_env = os.environ.get("HERMES_DEV_BILLING_FIXTURE")
            saved_nb = sys.modules.get("hermes_cli.nous_billing")
            fake = types.ModuleType("hermes_cli.nous_billing")
            class _AuthErr(Exception):
                pass
            class _BillErr(Exception):
                pass
            fake.BillingAuthError = _AuthErr
            fake.BillingError = _BillErr
            fake.classify_billing_lookup_failure = lambda exc: "failure-kind"
            fake._absolutize_portal_url = lambda u: u
            fake.resolve_portal_base_url = lambda: "https://portal.example"
            fake.get_billing_state = lambda timeout=None: {"org": {"id": "org-1", "role": "OWNER"}, "balanceUsd": "3.40", "cliBillingEnabled": True, "card": {"brand": "Visa", "last4": "4242"}}
            try:
                sys.modules["hermes_cli.nous_billing"] = fake
                os.environ.pop("HERMES_DEV_BILLING_FIXTURE", None)
                st = mod.build_billing_state(timeout=5)
                return "%s:%s:%s" % (st.logged_in, st.balance_usd, st.portal_url)
            finally:
                if saved_env is None:
                    os.environ.pop("HERMES_DEV_BILLING_FIXTURE", None)
                else:
                    os.environ["HERMES_DEV_BILLING_FIXTURE"] = saved_env
                if saved_nb is None:
                    sys.modules.pop("hermes_cli.nous_billing", None)
                else:
                    sys.modules["hermes_cli.nous_billing"] = saved_nb
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
