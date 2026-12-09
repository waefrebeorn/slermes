"""twin for tools/audio_container.py:sniff_container (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "speech/audio_container.py"
    PY_FN = "sniff_container"
    C_FN = "sniff_container"

    def call(self, inp, inputs, idx=0):
        # sniff_container takes bytes; fixtures are hex text
        # (mirrors the harness's hex decode). The fn moved
        # tools/audio_container.py -> speech/audio_container.py.
        return self._fn(bytes.fromhex(inp))

    def norm(self, c, result):
        c.valstr(str(int(result)) if isinstance(result, (int, bool)) and not isinstance(result, str) else ("0" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
