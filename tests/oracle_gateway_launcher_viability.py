"""oracle_gateway_launcher_viability.py -- recompute the launcher-viability decisions from the reference.

The reference module reaches into hermes_cli.gateway, hermes_cli._launchers, pm.environments,
hermes_constants and pathlib. Those are stubbed here per case from the same fields the C harness reads,
so both sides answer the same question and the comparison is about the decision, not about plumbing.
"""
import io
import json
import sys
import types
from pathlib import Path
import os

REF = os.path.join(os.environ.get("SLERMES_QUARRY", "C:/Users/eman5/hermes-agent"), "hermes_cli\gateway_launcher_viability.py")
def _mod(name):
    m = types.ModuleType(name)
    sys.modules[name] = m
    return m


def install_stubs(case):
    """Mirror of the C harness's d_* functions, driven by the same case fields."""
    root = "proj-root"
    home = "/h"

    hc = _mod("hermes_cli")
    hc.__path__ = []
    gw = _mod("hermes_cli.gateway")
    gw.PROJECT_ROOT = Path(root)
    gw.get_hermes_home = lambda: Path(home)

    def _identity(run_as_user):
        if not run_as_user:
            raise TypeError("getpwnam() argument must be str")
        return run_as_user, "users", f"/home/{run_as_user}", 1000

    gw._system_service_identity = _identity
    gw._remap_path_for_user = lambda path, home_dir: "/r"
    gw._hermes_home_for_target_user = lambda home_dir: f"{home_dir}/.hermes"
    hc.gateway = gw

    launchers = _mod("hermes_cli._launchers")
    launchers.publishes_service_launcher = lambda r: case.get("publishes", "yes") == "yes"
    hc._launchers = launchers

    pm = _mod("pm")
    pm.__path__ = []
    envs = _mod("pm.environments")
    kind = case.get("venv", "ok")

    def _committed(r):
        if kind == "ok":
            return case.get("venv_path", "/v")
        if kind == "none":
            return None
        if kind == "raise_perm":
            exc = PermissionError("installs/<key>")
            err = RuntimeError("cannot read install record")
            err.__cause__ = exc
            raise err
        err = RuntimeError("install record is not a readable file")
        raise err

    envs.own_state_committed_venv = _committed
    envs.named_install_state_dir = lambda: (case.get("named_state") or None)
    envs.own_install_state_dir = lambda r: Path("/state")
    envs.site_packages = lambda env: Path(case.get("site_packages", "/v/lib/site-packages"))
    pm.environments = envs

    # own_state_committed_venv / site_packages must look like Paths for .is_dir()
    real_committed = envs.own_state_committed_venv
    envs.own_state_committed_venv = lambda r: (None if real_committed(r) is None else Path(real_committed(r) or "/v"))

    consts = _mod("hermes_constants")

    def _set(h):
        consts._bound = h
        return h

    consts.set_hermes_home_override = _set
    consts.reset_hermes_home_override = lambda tok: None


def load_ref():
    src = open(REF, encoding="utf-8").read()
    ns = {"__name__": "hermes_cli.gateway_launcher_viability", "__doc__": None}
    exec(compile(src, REF, "exec"), ns)  # noqa: S102 -- the reference's own source
    return ns


def _posix(v):
    """The reference runs on POSIX, where str(Path("/h")) is "/h"; on this host pathlib renders \h."""
    if isinstance(v, str):
        return v.replace(chr(92), "/")
    if isinstance(v, list):
        return [_posix(x) for x in v]
    return v


def main():
    bad = 0
    seen = 0
    real_is_dir = Path.is_dir
    real_is_file = Path.is_file

    # stdin is the harness's bytes: on this host sys.stdin decodes with the ANSI code page and died on
    # the UTF-8 ✗ the refusal message carries ("can't decode byte 0x8b"), so read bytes explicitly.
    for line in sys.stdin.buffer.read().decode("utf-8", "replace").splitlines():
        line = line.strip()
        if not line.startswith("{"):
            continue
        case = json.loads(line)
        fn = case.get("fn", "scope")
        install_stubs(case)

        # pathlib probes answer from the case, as the harness's d_is_dir / d_is_file do.
        site_is_dir = case.get("site_is_dir", True)
        facts = case.get("facts", False)
        Path.is_dir = lambda self, _d=site_is_dir: _d
        Path.is_file = lambda self, _f=facts: bool(_f) and str(self).endswith("facts.json")

        ns = load_ref()
        seen += 1
        want = {}
        prints = []
        ns["print"] = lambda *a, **k: prints.append(" ".join(str(x) for x in a))
        try:
            if fn == "scope":
                if case.get("system") and not case.get("run_as_user"):
                    try:
                        ns["service_launcher_scope"](system=True, run_as_user=None)
                        want = {"raise": ""}
                    except TypeError as exc:
                        want = {"raise": "TypeError: " + str(exc)}
                else:
                    root, home, owner = ns["service_launcher_scope"](
                        system=case.get("system", False), run_as_user=case.get("run_as_user") or None)
                    want = {"root": str(root), "home": str(home),
                            "owner": [owner[1], owner[0]] if owner else None}
            elif fn == "activation":
                want = {"reason": ns["launcher_activation_failure"](Path("proj-root"))}
            elif fn == "definition":
                got = ns["definition_launcher_failure"](case.get("definition", ""),
                                                        system=case.get("system", False),
                                                        run_as_user=case.get("run_as_user") or None)
                want = ({"out_root": str(got[0]), "reason": got[1]} if got
                        else {"out_root": None, "reason": None})
            else:
                refused = ns["refuse_unbootable_launcher_write"](
                    case.get("definition", ""), case.get("kind", "unit"),
                    system=case.get("system", False), run_as_user=case.get("run_as_user") or None)
                want = {"refused": refused, "printed": "\n".join(prints)}
        except Exception as exc:  # noqa: BLE001
            want = {"raise": type(exc).__name__ + ": " + str(exc)}

        want = {k: _posix(v) for k, v in want.items()}
        for key, val in want.items():
            if case.get(key) != val:
                bad += 1
                print("  MISMATCH %s (%s.%s): C=%s PY=%s"
                      % (case.get("case"), fn, key, json.dumps(case.get(key)), json.dumps(val)))
                break

    Path.is_dir = real_is_dir
    Path.is_file = real_is_file
    print("ORACLE gateway_launcher_viability: %d cases, %d mismatches" % (seen, bad))


main()
