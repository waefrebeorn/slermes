"""twin for tools/file_operations_search.py::SearchMixin._quote_executable.

It is a METHOD on SearchMixin, and the generic TwinBase resolver looks the name up on the module -- which
raises AttributeError, so every Python cup was the same ERROR. The twin builds a bare mixin instance with
env=None (the reference's env_uses_host_filesystem(None) is False -> shell quoting branch).
"""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "tools/file_operations_search.py"
    PY_FN = "_quote_executable"
    C_FN = "quote_executable"

    def call(self, inp, inputs, idx=0):
        from tools.file_operations_search import SearchMixin

        class _O(SearchMixin):
            env = None

        return _O()._quote_executable("" if inp is None else str(inp))

    def norm(self, c, result):
        c.valstr("" if result is None else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
