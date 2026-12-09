"""twin for agent/context_compressor.py:_automatic_compression_blocked (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "agent/context_compressor.py"
    PY_FN = "_automatic_compression_blocked"
    C_FN = "ctxc_u_automatic_compression_blocked"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        import time as _time
        fx = _json.loads(inp)
        mod = _sys.modules.get("agent.context_compressor")
        obj = mod.ContextCompressor.__new__(mod.ContextCompressor)
        now = _time.monotonic()
        wall = _time.time()
        obj._summary_failure_cooldown_until = (
            now + fx["cooldown_in"] if fx.get("cooldown_in") is not None else 0.0)
        obj._structural_no_op_backoff_until = (
            now + fx["structural_in"] if fx.get("structural_in") is not None else 0.0)
        obj._ineffective_compression_count = fx.get("ineffective") or 0
        obj._fallback_compression_streak = 0
        obj._anti_thrash_recovery_deadline = (
            wall + fx["deadline_in"] if fx.get("deadline_in") is not None else 0.0)
        obj.quiet_mode = True

        def _set_deadline(d):
            obj._anti_thrash_recovery_deadline = d

        def _record_verdict(count):
            obj._ineffective_compression_count = count

        def _refresh_cooldown(refresh=False):
            if fx.get("refresh_cooldown_in") is not None:
                obj._summary_failure_cooldown_until = now + fx["refresh_cooldown_in"]
            else:
                obj._summary_failure_cooldown_until = 0.0

        def _load_ineff():
            obj._ineffective_compression_count = fx.get("refresh_ineffective") or 0

        obj._set_anti_thrash_recovery_deadline = _set_deadline
        obj._record_ineffective_compression_verdict = _record_verdict
        obj.get_active_compression_failure_cooldown = _refresh_cooldown
        obj._load_ineffective_compression_count = _load_ineff
        blocked = obj._automatic_compression_blocked(
            ignore_cooldown=bool(fx.get("ignore_cooldown")))
        dl = obj._anti_thrash_recovery_deadline
        cat = "0" if dl == 0.0 else ("armed" if dl > _time.time() else "past")
        return "%s|%s|%s" % ("true" if blocked else "false", cat,
                             obj._ineffective_compression_count)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
