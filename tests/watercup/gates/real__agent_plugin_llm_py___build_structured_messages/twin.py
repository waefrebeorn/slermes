"""twin for agent/plugin_llm.py:_build_structured_messages."""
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
import types
from datetime import datetime, timedelta, timezone, UTC
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/plugin_llm.py"
    PY_FN = "_build_structured_messages"
    C_FN = "_build_structured_messages"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            TextCls = vars(mod).get("PluginLlmTextInput")
            msgs = mod._build_structured_messages(instructions="Do it", inputs=[TextCls("hello"), {"type": "text", "text": "world"}], json_mode=True, json_schema={"type": "object"}, schema_name="Thing", system_prompt="Be helpful")
            return "%d:%s:%s:%d" % (len(msgs), msgs[0]["content"].split(chr(10) + chr(10))[0], msgs[1]["content"][0]["text"].split(chr(10))[0], len(msgs[1]["content"]))
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
