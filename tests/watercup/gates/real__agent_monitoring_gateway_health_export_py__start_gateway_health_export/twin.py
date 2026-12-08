"""twin for agent/monitoring/gateway_health_export.py:start_gateway_health_export."""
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
    PY_MODULE = "agent/monitoring/gateway_health_export.py"
    PY_FN = "start_gateway_health_export"
    C_FN = "start_gateway_health_export"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            import agent.monitoring.otlp_exporter as _oe
            mod = self._mod
            orig_enabled = mod._enabled
            orig_cfg = mod._gateway_health_config
            orig_req = _oe._require_sdk
            orig_start_streaming = _oe.start_streaming
            orig_provider = mod._start_metric_provider
            orig_streamer_cls = mod.GatewayDiagnosticLogStreamer
            orig_emit_snap = mod._emit_snapshot_events
            orig_get_emitter = mod.emitter.get_emitter
            seen = []
            try:
                mod._enabled = lambda config: False
                a = mod.start_gateway_health_export({})
                mod._enabled = lambda config: True
                mod._gateway_health_config = lambda cfg: {"metrics_enabled": True, "diagnostic_events_enabled": True, "warning_error_events_enabled": False}
                _oe._require_sdk = lambda names, auto_install=True: {"OTLPMetricExporter": object}
                mod._start_metric_provider = lambda config, sdk: "provider-obj"
                _oe.start_streaming = lambda config, event_filter=None: "streamer-obj"
                class _FakeStreamer:
                    def __init__(self, config, sdk):
                        seen.append("streamer-init")
                mod.GatewayDiagnosticLogStreamer = _FakeStreamer
                mod.emitter.get_emitter = lambda: types.SimpleNamespace(subscribe=lambda s: seen.append("subscribed"))
                mod._emit_snapshot_events = lambda config: seen.append("emitted")
                b = mod.start_gateway_health_export({})
                return "%s:%s:%s:%s" % (a.enabled, a.reason, b.enabled, seen)
            finally:
                mod._enabled = orig_enabled
                mod._gateway_health_config = orig_cfg
                _oe._require_sdk = orig_req
                _oe.start_streaming = orig_start_streaming
                mod._start_metric_provider = orig_provider
                mod.GatewayDiagnosticLogStreamer = orig_streamer_cls
                mod._emit_snapshot_events = orig_emit_snap
                mod.emitter.get_emitter = orig_get_emitter
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
