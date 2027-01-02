"""Recompute the dimensionless 128-bin seat impulse in src/coupled/engine/mechanical.blood."""
from pathlib import Path
import numpy as np
from scipy.integrate import solve_ivp
from scipy.optimize import brentq

e = 0.1
b = brentq(lambda a: np.log1p(a) - np.log1p(-a*e) - a*(1+e), 1, 9.99999999999)


def release(t, z):
    return z[0]


def impact(t, z):
    x, v = z
    force = max(x, 0)*max(1+b*v, 0)
    return v, -force


release.direction = -1
release.terminal = True
sol = solve_ivp(impact, [0, 18], [0, 1], method="DOP853", events=release,
                rtol=1e-12, atol=1e-14, dense_output=True, max_step=.005)
assert sol.status == 1
x, v = sol.sol(np.linspace(0, sol.t[-1], 129))
assert abs(v[-1]+e) < 1e-9 and abs(sol.t[-1]-5.027200720809311) < 1e-8
weights = -np.diff(v)/(1+e)
assert weights.min() >= 0 and abs(weights.sum()-1) < 1e-10
source = (Path(__file__).resolve().parents[1]/"src/coupled/engine/mechanical.blood").read_text()
values = source.split("fn contact_weights()->Vec<f64> {")[1].split("[")[1].split("]")[0]
np.testing.assert_allclose(np.fromstring(values, sep=","), weights, rtol=0, atol=1e-9)
print("PASS compliant seat impulse, rebound and duration", sol.t[-1]*np.sqrt(.045/65e6))
