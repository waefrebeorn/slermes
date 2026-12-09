"""twin for agent/image_gen_registry.py:ProviderRegistry.register
(decision outcome rendered)."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/image_gen_registry.py"
    PY_FN = "ProviderRegistry.register"
    C_FN = "igr_register_decide"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import logging as _logging
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("agent.image_gen_registry")
        cls = type(fx.get("cls_name") or "ImageGenProvider", (), {})
        reg = mod.ProviderRegistry(
            label=fx.get("label") or "Image", provider_cls=cls,
            logger=_logging.getLogger("twin"),
            builtin_names=frozenset(fx.get("builtin_names") or ()))
        for k in fx.get("existing") or []:
            reg._providers[k] = object()
        if fx.get("is_instance"):
            prov = cls.__new__(cls)
            prov.name = fx.get("name")
        else:
            prov = type(fx.get("type_name") or "object", (), {})()
        try:
            reg.register(prov)
        except TypeError as e:
            return "exc:TypeError:%s" % e
        except ValueError as e:
            return "exc:ValueError:%s" % e
        key = (fx.get("name") or "").strip() if isinstance(fx.get("name"), str) else ""
        if key in (fx.get("builtin_names") or []):
            return "collision:%s" % key
        if key in (fx.get("existing") or []):
            return "reregistered:%s" % key
        return "registered:%s" % key

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
