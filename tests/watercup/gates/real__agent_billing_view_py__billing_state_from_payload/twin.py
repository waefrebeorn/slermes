"""twin for agent/billing_view.py:billing_state_from_payload."""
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
    PY_FN = "billing_state_from_payload"
    C_FN = "billing_state_from_payload"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            payload = {
                "org": {"id": "org-1", "slug": "acme", "name": "Acme", "role": "OWNER"},
                "canChangePlan": True,
                "balanceUsd": "3.40",
                "cliBillingEnabled": True,
                "chargePresets": ["10", "25"],
                "bounds": {"minUsd": "5", "maxUsd": "500"},
                "card": {"brand": "Visa", "last4": "4242", "resolvedVia": "subPin"},
                "paymentMethod": {"kind": "link", "email": "a@b.c"},
                "monthlyCap": {"limitUsd": "100", "spentThisMonthUsd": "12.5"},
                "autoReload": {"enabled": True, "thresholdUsd": "5", "reloadToUsd": "25", "card": {"kind": "none"}},
                "keepGoingOnCredits": {"enabled": True},
            }
            st = mod.billing_state_from_payload(payload, portal_url="https://portal.example")
            return "%s:%s:%s:%s:%s:%s" % (st.org_id, st.balance_usd, ",".join(str(p) for p in st.charge_presets), st.card.brand if st.card else "-", st.keep_going_on_credits, st.portal_url)
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
