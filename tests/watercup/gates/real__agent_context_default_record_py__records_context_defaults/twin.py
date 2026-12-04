"""twin for agent/context_default_record.py:records_context_defaults.

The resolver is decorated with the REAL decorator, and the nested case really nests: the outer
resolver calls the inner decorated one, so the propagation rule under test is the reference's own.
"""
import json

import agent.context_default_record as cdr

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/context_default_record.py"
    PY_FN = "records_context_defaults"
    C_FN = "mm_recorded_resolution"

    def call(self, inp, inputs, idx=0):
        spec = json.loads(inp)
        mode = spec.get("mode", "")
        cdr._RECORDS.clear()
        cdr._LAST_DEFAULTED.set(None)

        def inner(model="inner", base_url="http://i"):
            if mode == "nested_default":
                cdr.mark_context_defaulted()
            return int(spec.get("inner_window", 0))

        @cdr.records_context_defaults
        def outer(model="", base_url=""):
            if mode in ("nested_default", "nested_known"):
                return inner()
            if mode == "default":
                cdr.mark_context_defaulted()
            return int(spec.get("window", 0))

        outer_flag = [False]
        token = cdr._DEFAULTED.set(outer_flag)      # an enclosing resolution
        try:
            ret = outer(spec.get("model", ""), spec.get("base_url", ""))
        finally:
            cdr._DEFAULTED.reset(token)

        last = cdr.last_defaulted_context_length()
        recorded = cdr.was_context_defaulted(ret, spec.get("model", ""), spec.get("base_url", ""))
        last_s = "None" if last is None else str(last)
        out = f"ret={ret};last={last_s};recorded={1 if recorded else 0};outer={1 if outer_flag[0] else 0}"
        cdr._RECORDS.clear()
        return out

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
