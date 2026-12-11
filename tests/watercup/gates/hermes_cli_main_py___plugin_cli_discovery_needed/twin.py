'''twin for batch399:_plugin_cli_discovery_needed.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/main.py'
    PY_FN = '_plugin_cli_discovery_needed'
    C_FN = 'cc399_plugin_discovery_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        _o1 = getattr(mod, '_first_positional_argv', None)
        _o2 = getattr(mod, '_BUILTIN_SUBCOMMANDS', None)
        if _o1 is not None:
            mod._first_positional_argv = lambda: fx.get('first')
        if _o2 is not None:
            mod._BUILTIN_SUBCOMMANDS = set(fx.get('builtins') or [])
        try:
            return str(mod._plugin_cli_discovery_needed())
        finally:
            if _o1 is not None:
                mod._first_positional_argv = _o1
            if _o2 is not None:
                mod._BUILTIN_SUBCOMMANDS = _o2

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
