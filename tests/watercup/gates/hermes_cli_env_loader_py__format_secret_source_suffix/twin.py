'''twin for hermes_cli/env_loader.py:format_secret_source_suffix.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/env_loader.py"
    PY_FN = "format_secret_source_suffix"
    C_FN = "el_format_suffix_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.env_loader")
        import types as _types
        import importlib as _il
        orig_src = getattr(mod, "get_secret_source", None)
        if orig_src is not None:
            mod.get_secret_source = lambda _v: fx.get("source")
        regmod = None
        orig_get = None
        try:
            regmod = _il.import_module("agent.secret_sources.registry")
            orig_get = getattr(regmod, "get_source", None)
        except Exception:
            regmod = None
        if regmod is not None:
            if fx.get("registry_raises"):
                def _boom(_name, scope=None):
                    raise RuntimeError("registry boom")
                regmod.get_source = _boom
            elif orig_get is not None:
                def _get(_name, scope=None):
                    lbl = fx.get("label")
                    return _types.SimpleNamespace(label=lbl) if lbl else None
                regmod.get_source = _get
        try:
            return mod.format_secret_source_suffix(fx.get("env_var") or "KEY")
        finally:
            if orig_src is not None:
                mod.get_secret_source = orig_src
            if regmod is not None and orig_get is not None:
                regmod.get_source = orig_get

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
