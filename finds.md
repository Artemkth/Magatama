# Findings

## MuMax3: fractional geometry (`EdgeSmooth`) inconsistency

- Demag uses the magnetic volume fraction `w`: `M_full = w * Msat * m`.
- Exchange and DMI fields ignore fractional weights (only distinguish magnetic cells from vacuum); their boundary remains staircase-like.
- Thermal noise uses the nominal cell volume, not `w * Vcell`.
- Reported exchange/DMI energy is weighted via `M_full`, so with unequal neighbouring weights it is generally not variationally consistent with the implemented field. Damping need not monotonically reduce that reported energy.
- Magatama: consider geometry-aware bond/face weights and consistent energy, field and thermal-volume discretization. Verify with a partial-cell test.

Sources: MuMax3 `master`: [demag.go](https://github.com/mumax/3/blob/master/engine/demag.go), [exchange.go](https://github.com/mumax/3/blob/master/engine/exchange.go), [dmi.cu](https://github.com/mumax/3/blob/master/cuda/dmi.cu), [temperature.go](https://github.com/mumax/3/blob/master/engine/temperature.go).
