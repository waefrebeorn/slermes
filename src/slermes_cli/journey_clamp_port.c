/* Port of slermes_cli/journey.py::_clamp for the water-cup gate.
 *
 * Python:
 *     def _clamp(v: float, lo: float, hi: float) -> float:
 *         return lo if v < lo else min(v, hi)
 *
 * Kept in its own translation unit on purpose: journey.c carries a large dependency graph, and this
 * gate only needs the clamp. It is NOT the same function as pty_win_clamp (win_pty_bridge.py::_clamp,
 * two int arguments) — the earlier gate was wired to that symbol by mistake, which is why it reported
 * a mismatch on every fixture.
 *
 * NaN note: Python's min(v, hi) returns v when hi < v is False, so a NaN v propagates as NaN. The
 * `hi < v ? hi : v` form below reproduces that exactly; the tempting `v < hi ? v : hi` would return hi.
 */
double w_journey_clamp(double v, double lo, double hi)
{
    if (v < lo) return lo;
    return (hi < v) ? hi : v;
}
