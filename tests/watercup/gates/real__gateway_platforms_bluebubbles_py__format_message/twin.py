"""twin for plugins/platforms/bluebubbles/adapter.py:format_message.

format_message is a METHOD on the adapter class, not a module-level function, so getattr(module, name) finds
nothing and the walker's fallback returned the input unchanged -- every padded fixture then disagreed with a
C side that was already correct. The twin now locates the class that defines the name and binds a bare
receiver (the body is one call: strip_markdown(content, keep_link_targets=True), which touches no instance
state).
"""
import json as _j

from watercup_twin_runtime import TwinBase


class _Self:
    """format_message touches no instance state."""


class _Twin(TwinBase):
    PY_MODULE = "plugins/platforms/bluebubbles/adapter.py"
    PY_FN = "format_message"
    C_FN = "bb_format_message"

    def _method(self):
        mod = self._mod
        direct = getattr(mod, self.PY_FN, None)
        if callable(direct):
            return direct
        # Only classes DEFINED here count. The adapter module also imports BasePlatformAdapter, whose
        # format_message is a different implementation; dir() reached it first and returned the base
        # method, which echoed the input back.
        for own_only in (True, False):
            for name in dir(mod):
                obj = getattr(mod, name)
                if not isinstance(obj, type):
                    continue
                if own_only and getattr(obj, "__module__", None) != mod.__name__:
                    continue
                if self.PY_FN not in obj.__dict__ and own_only:
                    continue
                fn = getattr(obj, self.PY_FN, None)
                if callable(fn):
                    return fn
        raise AttributeError("%s defines no %s" % (self.PY_MODULE, self.PY_FN))

    def call(self, inp, inputs, idx=0):
        raw = inp
        if isinstance(raw, str):
            try:
                raw = _j.loads(raw)
            except Exception:
                raw = inp
        if raw is None:
            raw = ""
        fn = self._method()
        if hasattr(fn, "__get__"):
            return fn.__get__(_Self(), _Self)(str(raw))
        return fn(str(raw))

    def norm(self, c, result):
        c.valstr("" if result is None else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
