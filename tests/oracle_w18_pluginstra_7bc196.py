#!/usr/bin/env python3
"""Differential oracle for w18_pluginstra_7bc196 / hermes_cli/plugins_transaction.py."""
import importlib.util, json, sys, types, tempfile
from pathlib import Path
import os
sys.stdin.reconfigure(encoding="utf-8", errors="replace")
sys.stdout.reconfigure(encoding="utf-8", errors="replace")

QUARRY = os.environ.get("SLERMES_QUARRY", "C:/Users/eman5/hermes-agent")
SRC = QUARRY + "/hermes_cli/plugins_transaction.py"
sys.path.insert(0, QUARRY)
if "hermes_cli" not in sys.modules:
    pkg = types.ModuleType("hermes_cli")
    pkg.__path__ = [QUARRY + "/hermes_cli"]
    sys.modules["hermes_cli"] = pkg

spec = importlib.util.spec_from_file_location("tx_live_w18", SRC)
live = importlib.util.module_from_spec(spec)
sys.modules["tx_live_w18"] = live
spec.loader.exec_module(live)

# _refresh_declared_dependencies late-binds all of these; fake them so only
# the pure "added specs" + refusal text branch varies.
class FakeDecl:
    def __init__(self, reqs, installs, external=False, unsatisfied=None):
        self.install_requirements = tuple(reqs)
        self.installs_packages = bool(installs)
        self.external = bool(external)
        # unsatisfied_requirements(after) is a seam: the base environment may already satisfy some listed specs.
        self.unsatisfied = tuple(reqs) if unsatisfied is None else tuple(unsatisfied)

_decls = {}
_enabled = []

pm = types.ModuleType("pm"); pm.__path__ = []; sys.modules["pm"] = pm
pmpd = types.ModuleType("pm.plugin_declarations")
pmpd.read_python_declaration = lambda path: _decls[str(path)]
pmpd.manifest_version_error = lambda manifest, name: None
# A hand-listed stub rots one import per release: plugins_transaction.py also imports needs_workspace_member from this
# module (pm/plugin_declarations.py:977), and "unknown location" made every case an ImportError. Bind the REAL module's
# namespace underneath and override only what the case must control.
_real_pmpd = None
def _load_real_pmpd():
    global _real_pmpd
    if _real_pmpd is None:
        _s = importlib.util.spec_from_file_location(
            "_real_pm_plugin_declarations", QUARRY + "/pm/plugin_declarations.py")
        _m = importlib.util.module_from_spec(_s)
        sys.modules["_real_pm_plugin_declarations"] = _m
        _s.loader.exec_module(_m)
        _real_pmpd = _m
    return _real_pmpd
def _pmpd_getattr(name):
    return getattr(_load_real_pmpd(), name)
pmpd.__getattr__ = _pmpd_getattr
# The two membership questions the gate asks (:78-84) are properties of the declaration the case supplies:
# needs_workspace_member(decl) == decl.installs_packages, unsatisfied_requirements(decl) == decl.install_requirements.
# first rule of assess_workspace_membership (pm/plugin_declarations.py:914), which the oracle CAN state exactly:
# external, or neither installs nor requirements. The rest of the assessment needs the base environment and the
# pyproject, i.e. it is a boundary the fixture does not model (so no case may claim to have exercised it).
pmpd.needs_workspace_member = lambda decl, **k: (
    (not decl.external) and (bool(decl.installs_packages) or bool(tuple(decl.install_requirements))))
pmpd.unsatisfied_requirements = lambda decl, **k: tuple(decl.unsatisfied)
sys.modules["pm.plugin_declarations"] = pmpd
pmws = types.ModuleType("pm.workspace")
pmws.enabled_plugin_dirs = lambda installing=None: _enabled
pmws.install_node_sidecar = lambda *a, **k: None
sys.modules["pm.workspace"] = pmws
rs = types.ModuleType("hermes_cli.runtime_state")
rs._bytes = lambda p: b""
sys.modules["hermes_cli.runtime_state"] = rs
pc = types.ModuleType("hermes_cli.plugins_cmd")
class PluginOperationError(Exception): pass
pc.PluginOperationError = PluginOperationError
pc._console = lambda: None
sys.modules["hermes_cli.plugins_cmd"] = pc

class NamedPath:
    """Real path for filesystem ops, but .name is exactly the fixture value."""
    def __init__(self, real, name):
        self._real = real
        self.name = name
    def __truediv__(self, other):
        return self._real / other
    def resolve(self):
        return self._real.resolve()
    def __str__(self):
        return str(self._real)

def compute(r):
    before = r.get("before_reqs", [])
    after = r.get("after_reqs", [])
    with tempfile.TemporaryDirectory() as d:
        real_target = Path(d) / "t"; real_target.mkdir()
        staged = Path(d) / "s"; staged.mkdir()
        target = NamedPath(real_target, r.get("target_name", ""))
        _decls.clear()
        _decls[str(target)] = FakeDecl(before, r.get("before_installs", False),
                                       r.get("before_external", False))
        _decls[str(staged)] = FakeDecl(after, r.get("after_installs", False),
                                       r.get("after_external", False), r.get("unsatisfied_after"))
        _enabled[:] = [target.resolve()]
        try:
            live._refresh_declared_dependencies(
                target, staged, {"name": "plug"}, interactive=False)
            return None
        except PluginOperationError as exc:
            return str(exc)

cases = mism = 0
for line in sys.stdin:
    line = line.strip()
    if not line: continue
    try:
        r = json.loads(line)
    except Exception:
        continue
    if r.get("func") is None: continue
    cases += 1
    try:
        py = compute(r)
    except Exception as exc:
        print(f"ORACLE w18_pluginstra_7bc196: live raised {exc!r} case {r.get('case')}", file=sys.stderr)
        mism += 1
        continue
    got = r.get("out")
    if py != got:
        mism += 1
        print(f"MISMATCH w18_pluginstra_7bc196 {r.get('func')} case={r.get('case')} py={py!r} c={got!r}", file=sys.stderr)
print(f"ORACLE w18_pluginstra_7bc196: {cases} cases, {mism} mismatches")
sys.exit(1 if mism else 0)
