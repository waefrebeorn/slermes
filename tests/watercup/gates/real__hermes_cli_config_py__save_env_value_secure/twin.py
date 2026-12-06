import json

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/config.py"
    PY_FN = "save_env_value_secure"
    C_FN = "cfg_save_env_value_secure_core"

    def call(self, inp, inputs, idx=0):
        key, val, ok_s = inp.split("|", 2)
        import hermes_cli.credential_lifecycle as cl
        calls = []
        saved = cl.save_provider_env_credential
        if ok_s == "1":
            cl.save_provider_env_credential = lambda k, v: calls.append((k, v))
        else:
            def _raise(k, v):
                raise ValueError("lifecycle refused")
            cl.save_provider_env_credential = _raise
        try:
            result = self._fn(key, val)
        except Exception:
            return "raise"
        finally:
            cl.save_provider_env_credential = saved
        return json.dumps(result)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
