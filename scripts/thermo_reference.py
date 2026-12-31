"""Optional Cantera 3.2 reference. No Cantera dependency in the renderer."""
import cantera as ct

gas = ct.Solution("gri30.yaml")
afr = 13.4
fuel_mass = 8*gas.atomic_weight("C") + 18*gas.atomic_weight("H")
oxygen = afr*fuel_mass / (2*gas.atomic_weight("O") + 7.52*gas.atomic_weight("N"))
co2 = 2*oxygen - 17
products = dict(CO2=co2, CO=8-co2, H2O=9, N2=oxygen*3.76)
gas.TP = 300, 101325


def formation(species):
    return gas.standard_enthalpies_RT[gas.species_index(species)]*ct.gas_constant*300


loss = (8-co2)*(formation("CO")+.5*formation("O2")-formation("CO2"))/fuel_mass
assert abs(loss-6707842.566974) < 1e-5
constants = []
for composition in [dict(N2=3.76, O2=1), products]:
    gas.TPX = 300, 101325, composition
    constants.append(ct.gas_constant/gas.mean_molecular_weight)
    u = gas.int_energy_mass
    print(composition, "T, cp, referenced u, frozen c (SI)")
    for t in [300, 1000, 1600, 2700, 3500]:
        gas.TP = t, 101325
        print(t, gas.cp_mass, gas.int_energy_mass-u+246000, gas.sound_speed)
offset = 246000+300*((afr+1)*constants[1]-afr*constants[0])
print("R endpoints, heat fraction, reference enthalpy", constants, 1-loss/44e6, offset)
assert abs(offset-373822.9304331576) < 1e-6
