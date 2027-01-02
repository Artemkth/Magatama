# Findings

## MuMax3: fractional geometry (`EdgeSmooth`) inconsistency

- Demag uses the magnetic volume fraction `w`: `M_full = w * Msat * m`.
- Exchange and DMI fields ignore fractional weights (only distinguish magnetic cells from vacuum); their boundary remains staircase-like.
- Thermal noise uses the nominal cell volume, not `w * Vcell`.
- Reported exchange/DMI energy is weighted via `M_full`, so with unequal neighbouring weights it is generally not variationally consistent with the implemented field. Damping need not monotonically reduce that reported energy.
- Magatama: consider geometry-aware bond/face weights and consistent energy, field and thermal-volume discretization. Verify with a partial-cell test.

Sources: MuMax3 `master`: [demag.go](https://github.com/mumax/3/blob/master/engine/demag.go), [exchange.go](https://github.com/mumax/3/blob/master/engine/exchange.go), [dmi.cu](https://github.com/mumax/3/blob/master/cuda/dmi.cu), [temperature.go](https://github.com/mumax/3/blob/master/engine/temperature.go).

## Future: discrete interlayer exchange and curved/cut-cell boundaries

- Treat interlayer exchange as exact discrete Heisenberg bonds, not a continuum derivative: `E_ij = -J_ij * S_ij * dot(m_i, m_j)` (`J` in J/m², `S` magnetic contact/overlap area).
- Derive fields from the same symmetric bond energy: `B_i = sum_j(J_ij * S_ij * m_j) / (Ms_i * V_i)`. Supports one-to-many layer coupling via overlap areas; count each physical bond once in energy.
- At curved boundaries, a voxel may have 1–5 exposed faces (even 6 if isolated). Integrate surface terms over every exposed patch using its area and normal; do not simply average by face count. Use shared magnetic face areas for exchange and actual magnetic volumes for field normalization.
- Watch for tiny cut cells: large `S/V` ratios can introduce stiff dynamics and constrain explicit timesteps. Investigate stabilization/merging later.
