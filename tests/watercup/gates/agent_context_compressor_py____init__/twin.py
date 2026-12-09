"""twin for agent/context_compressor.py:__init__."""
from watercup_twin_runtime import TwinBase


def _fmt(v):
    if v is None:
        return "null"
    if isinstance(v, bool):
        return "true" if v else "false"
    if isinstance(v, float) and v == int(v):
        return str(int(v))
    return str(v)


class _Twin(TwinBase):
    PY_MODULE = "agent/context_compressor.py"
    PY_FN = "__init__"
    C_FN = "cc_init_compressor_state"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("agent.context_compressor")
        obj = mod.ContextCompressor(**fx)
        return "|".join([
            obj.model, obj.tail_mode, _fmt(obj.threshold_percent),
            _fmt(obj.threshold_tokens_cap), _fmt(obj.protect_first_n),
            _fmt(obj.proactive_prune_tokens), _fmt(obj.proactive_prune_min_result_chars),
            _fmt(obj.proactive_prune_min_reclaim_tokens), _fmt(obj.summary_target_ratio),
            _fmt(obj.max_tokens), _fmt(obj.compression_count),
            "true" if obj._log_init_summary else "false",
            _fmt(obj._micro_compact_cursor),
            "null" if obj._previous_summary is None else "set",
        ])

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
