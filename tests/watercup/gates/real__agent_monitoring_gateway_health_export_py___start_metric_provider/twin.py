"""twin for agent/monitoring/gateway_health_export.py:_start_metric_provider."""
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
    PY_FN = "_start_metric_provider"
    C_FN = "_start_metric_provider"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            Metric = vars(mod).get("GatewayMetric")
            orig_kw = mod._exporter_kwargs
            orig_res = mod._runtime_resource_attributes
            orig_read = mod._read_runtime_snapshot
            seen = {"gauges": []}
            class _Meter:
                def create_observable_gauge(self, name, callbacks=None):
                    seen["gauges"].append((name, callbacks))
            class _Provider:
                def __init__(self, metric_readers=None, resource=None):
                    self.readers = metric_readers
                    self.resource = resource
                def get_meter(self, name):
                    seen["meter_name"] = name
                    return _Meter()
            def _Obs(value, attrs):
                return types.SimpleNamespace(value=value, attributes=attrs)
            sdk = {
                "OTLPMetricExporter": lambda **kw: seen.__setitem__("exporter_kw", kw) or "exporter-obj",
                "PeriodicExportingMetricReader": lambda exporter, export_interval_millis=None: ("reader", exporter, export_interval_millis),
                "Resource": types.SimpleNamespace(create=lambda attrs: ("resource", attrs)),
                "MeterProvider": _Provider,
                "Observation": _Obs,
            }
            try:
                mod._exporter_kwargs = lambda config, signal: {"endpoint": "http://x", "headers": None}
                mod._runtime_resource_attributes = lambda config, telemetry_scope=None: {"svc": "gw"}
                mod._read_runtime_snapshot = lambda config: types.SimpleNamespace(metrics=[Metric(name="hermes.gateway.up", value=9, attributes={"a": 1})])
                provider = mod._start_metric_provider({}, sdk)
                cb = seen["gauges"][0][1][0]
                obs = cb()
                return "%s:%d:%s:%d" % (seen.get("meter_name"), len(seen["gauges"]), obs[0].value if obs else "-", provider is not None)
            finally:
                mod._exporter_kwargs = orig_kw
                mod._runtime_resource_attributes = orig_res
                mod._read_runtime_snapshot = orig_read
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
