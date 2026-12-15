"""twin for hermes_cli/providers.py::custom_provider_aliases.

OBSERVABLE = sorted(aliases) joined by '|'. The old twin folded str(frozenset) -- an unordered repr -- so
two runs could disagree with each other, let alone with C.
"""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/providers.py"
    PY_FN = "custom_provider_aliases"
    C_FN = "hermes_cli_providers_custom_provider_aliases"

    def call(self, inp, inputs, idx=0):
        raw = "" if inp in (None, "NULL") else str(inp)
        raw = raw.replace("\\t", "\t")  # the fixture carries a literal backslash-t; the harness decodes it too
        display, key = (raw.split("\t", 1) + [""])[:2] if "\t" in raw else (raw, "")
        return "|".join(sorted(self._fn(display, key)))

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else "")


_t = _Twin()
trace = _t.trace
run = _t.run
