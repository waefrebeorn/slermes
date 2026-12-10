'''twin for batch215:register_from_config.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/shell_hooks.py'
    PY_FN = 'register_from_config'
    C_FN = 'cc215_register_from_config_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import types as _types, copy as _copy, json as _j, pathlib as _pl
        import hermes_cli.plugins as _plg
        _saved = {}
        def _patch(name, val):
            _saved[name] = getattr(mod, name, None)
            setattr(mod, name, val)
        _specs = [_types.SimpleNamespace(event=s.get('event'), command=s.get('command'))
                  for s in (fx.get('specs') or [])]
        _patch('_hook_specs', lambda cfg: (list(_specs), True))
        _patch('_home_key', lambda *a, **k: fx.get('home_key') or '')
        _patch('_key', lambda home_key, spec: f"{home_key}:{spec.event}:{spec.command}")
        _patch('_registered', set(fx.get('registered_keys') or []))
        _patch('_resolve_effective_accept', lambda cfg, arg: bool(fx.get('accept')))
        _patch('_MSG', None) if False else None
        _patch('allowlisted_pairs', lambda: _copy.deepcopy(fx.get('allowed')))
        def _consented(spec, accept, allowed, prompt=False):
            return _specs.index(spec) in (fx.get('consented_idx') or [])
        _patch('_consented', _consented)
        _patch('_wire', lambda manager, home_key, consented: _copy.deepcopy(fx.get('wired')))
        _patch('allowlist_path', lambda: _pl.Path('allowlist.json'))
        _o_pm = _plg.get_plugin_manager
        _plg.get_plugin_manager = lambda: _types.SimpleNamespace()
        try:
            _r = mod.register_from_config({}, accept_hooks=bool(fx.get('accept_hooks_arg')),
                                          interactive=bool(fx.get('interactive')))
            return _j.dumps(_r, sort_keys=True)
        finally:
            _plg.get_plugin_manager = _o_pm
            for _n, _v in _saved.items():
                setattr(mod, _n, _v)

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
