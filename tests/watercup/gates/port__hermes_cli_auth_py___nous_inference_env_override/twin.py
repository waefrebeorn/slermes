'''twin for hermes_cli/auth.py:_nous_inference_env_override.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/auth_nous.py'
    PY_FN = '_nous_inference_env_override'
    C_FN = 'auth52_nous_inference_env_override_json'
    NORM_NONE = True

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        import sys as _sys
        _nm = _sys.modules['hermes_cli.auth_nous']
        _orig = _nm._scoped_operator_override
        def _scoped(*names):
            if fx.get('raises_unscoped'):
                from agent.secret_scope import UnscopedSecretError as _U
                raise _U('no scope')
            _env = fx.get('env') or {}
            for _n in names:
                _v = _env.get(_n)
                if _v:
                    return _v
            return None
        _nm._scoped_operator_override = _scoped
        try:
            return _nm._nous_inference_env_override()
        finally:
            _nm._scoped_operator_override = _orig

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
