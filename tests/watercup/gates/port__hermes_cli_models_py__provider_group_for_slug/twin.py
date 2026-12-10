'''twin for hermes_cli/models.py:provider_group_for_slug.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/models.py"
    PY_FN = "provider_group_for_slug"
    C_FN = "mcs34_provider_group_for_slug_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        import hermes_cli.models_catalog_static as _mcs
        _orig = getattr(_mcs, "_SLUG_TO_GROUP", None)
        _mcs._SLUG_TO_GROUP = fx.get("slug_map") or {}
        try:
            return _mcs.provider_group_for_slug(fx.get("slug"))
        finally:
            if _orig is not None:
                _mcs._SLUG_TO_GROUP = _orig

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
