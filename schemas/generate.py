"""Generate versioned JSON Schema contracts. No runtime dependence."""
import json
from pathlib import Path
P=Path(__file__).parent
def number(lo,hi,desc):return dict(type="number",minimum=lo,maximum=hi,description=desc)
def integer(lo,hi,desc):return dict(type="integer",minimum=lo,maximum=hi,description=desc)
def obj(properties,desc=""):return dict(type="object",description=desc,required=list(properties),properties=properties,additionalProperties=False)
def arr(item,lo,hi,desc):return dict(type="array",items=item,minItems=lo,maxItems=hi,description=desc)
def save(name,schema,title):
 schema={"$schema":"https://json-schema.org/draft/2020-12/schema","title":title,**schema}
 (P/name).write_text(json.dumps(schema,indent=2)+"\n")
valve=obj(dict(open_deg=number(0,719.999,"Opening relative to cylinder firing TDC, crank degrees in a 720-degree cycle"),duration_deg=number(90,360,"Opening duration, crank degrees"),diameter_mm=number(10,70,"Valve head diameter, mm"),max_lift_mm=number(1,22,"Peak cam lift, mm"),count=integer(1,4,"Parallel valves per cylinder"),discharge=number(.1,1,"Orifice discharge coefficient")),"Smooth cam lift envelope")
comb=obj(dict(model={"enum":["wiebe","flame"]},spark_advance_deg=number(0,60,"Degrees before firing TDC"),burn_duration_deg=number(15,100,"Wiebe burn duration in crank degrees"),wiebe_shape=number(.5,4,"Wiebe exponent shape"),efficiency=number(.1,1,"Fraction of fuel LHV admitted as heat"),air_fuel_ratio=number(8,25,"Fuel-air mixture by mass (air / fuel)"),fuel_lhv_j_kg=number(20000000,50000000,"Fuel lower heating value J/kg"),wall_temp_k=number(300,650,"Effective wall temperature K"),wall_h_w_m2k=number(10,1000,"Effective wall heat-transfer coefficient"),cycle_variation=number(0,.25,"Seeded cycle-to-cycle combustion heat and duration variation"),burn_rpm_exponent=number(0,.8,"Power law relating burn duration in crank degrees to RPM")))
intake=obj(dict(plenum_l=number(.2,30,"Intake plenum volume in litres"),throttle_diameter_mm=number(10,150,"Throttle bore in mm"),idle_area_fraction=number(.001,.2,"Minimum open area fraction"),air_temp_k=number(240,500,"Charge temperature K, including assumed intercooling"),ambient_pa=number(60000,120000,"Ambient pressure Pa")))
turbo=obj(dict(enabled=dict(type="boolean"),count=integer(1,4,"Identical turbochargers sharing aggregate flow"),inertia_kg_m2=number(.000001,.001,"Shaft inertia per turbo"),compressor_radius_m=number(.012,.075,"Compressor impeller effective radius m"),compressor_efficiency=number(.25,.9,"Compressor efficiency"),turbine_efficiency=number(.25,.9,"Turbine efficiency"),turbine_throat_m2=number(.00005,.005,"Effective turbine throat area per turbo"),wastegate_area_m2=number(.00002,.006,"Additional wastegate area per turbo"),max_shaft_rpm=number(30000,250000,"Shaft speed ceiling"),max_boost_pa=number(0,200000,"Maximum gauge pressure above ambient"),drag_w_at_max=number(1,3000,"Mechanical parasitic watts at speed ceiling"),blade_count=integer(4,25,"Compressor blade count for blade-pass source"),whistle_gain=number(0,1,"Blade-pass acoustic coupling")),"Mean-flow shaft-energy approximation, not a measured turbo map")
cyl=obj(dict(id=integer(1,2147483647,"Unique cylinder identifier"),bank=integer(0,3,"Zero-based exhaust bank index"),fire_deg=number(0,719.999,"Firing TDC position in global 720-degree cycle"),primary_length_m=number(.05,4,"Exhaust primary length m"),primary_diameter_m=number(.015,.15,"Primary inside diameter m"),primary_end_diameter_m=number(.015,.15,"Primary downstream diameter; area varies linearly"),fuel_trim=number(.5,1.5,"Per-cylinder heat-release multiplier")))
exh=obj(dict(length_m=number(.1,5,"Collector-to-outlet effective acoustic length"),diameter_m=number(.02,.2,"Collector inlet diameter"),outlet_diameter_m=number(.02,.2,"Tailpipe outlet diameter; area varies linearly"),gas_temp_k=number(300,1300,"Mean hot-gas temperature; determines propagation speed"),attenuation_per_m=number(.001,3,"One-way pressure-amplitude loss nepers per metre"),open_reflection=number(0,.98,"Low-frequency open-end reflection magnitude"),muffler_cutoff_hz=number(200,18000,"Effective muffler rolloff"),backpressure_pa=number(0,50000,"Mean exhaust backpressure above ambient"),pan=number(-1,1,"Stereo outlet panning"),collector_volume_l=number(.1,8,"Finite-volume collector plenum volume litres"),microphone_distance_m=number(.15,10,"Free-field microphone distance"),jet_noise_gain=number(0,1,"Flow-dependent turbulent radiation coupling"),radiation_pressure_mix=number(0,1,"Near-field pressure body contribution"),radiation_source={"enum":["mass","volume"]},jet_model={"enum":["legacy","strouhal"]},pipe_wall_model={"enum":["legacy","physical"]},pipe_wall_temp_k=number(250,1300,"Prescribed exhaust wall temperature K"),pipe_roughness_m=number(0,.001,"Pipe roughness in metres"),pipe_heat_scale=number(0,2,"Multiplier for convective HTC"),outlet_model={"enum":["pressure","radiation"],"description":"Pressure-open baseline or causal unflanged-pipe radiation load; latter requires higher-order solver"},header_transient_gain=number(0,.05,"Independent broadband header pressure-change radiation coupling"),header_modes=arr(obj(dict(frequency_hz=number(100,10000,"Measured/estimated structural resonance frequency"),q=number(.6,25,"Modal quality factor"),gain=number(0,.01,"Pressure-to-velocity radiation coupling at 1m"))),0,8,"Independent header shell radiation modes; empty disables")))
crankshaft=obj(dict(inertia_kg_m2=number(.01,10,"Combined effective crankshaft inertia"),friction_nm=number(0,200,"Constant mechanical friction torque"),viscous_nm_per_rad_s=number(0,5,"Speed-proportional friction coefficient"),limiter_hysteresis_rpm=number(50,1000,"Fuel-cut limiter re-enable hysteresis")))
resonator=obj(dict(bank=integer(0,3,"Collector bank index"),length_m=number(.05,5,"Closed side-branch acoustic length"),diameter_m=number(.015,.2,"Side-branch bore"),gas_temp_k=number(300,1300,"Gas temperature"),attenuation_per_m=number(.001,3,"Propagation loss nepers/m"),closed_reflection=number(0,.999,"Closed-end positive reflection magnitude")))
mechanical=obj(dict(model={"enum":["legacy","modal"]},valve_mass_kg=number(.005,.2,"Effective moving valve mass"),lash_mm=number(0,1,"Effective seating clearance"),restitution=number(0,1,"Valve-seat restitution"),mic_distance_m=number(.15,10,"Block microphone distance"),modes=arr(obj(dict(frequency_hz=number(100,12000,"Measured or estimated structural mode"),q=number(.6,50,"Modal Q"),gain=number(0,.1,"Force-to-radiation coupling"),weights=arr(number(-1,1,"Per-cylinder modal participation"),1,16,"One weight per cylinder"))),0,16,"Structural response modes")))
engine=obj(dict(schema_version={"const":1},name=dict(type="string",minLength=1,maxLength=128),bore_mm=number(30,150,"Cylinder bore"),stroke_mm=number(25,160,"Stroke"),rod_mm=number(17.5,400,"Rod length; runtime also requires >= 0.7 stroke"),compression_ratio=number(5,20,"Geometric compression ratio"),redline_rpm=number(1000,20000,"Maximum commanded RPM"),intake_valve=valve,exhaust_valve=valve,combustion=comb,intake=intake,turbo=turbo,crankshaft=crankshaft,mechanical=mechanical,cylinders=arr(cyl,1,16,"Explicit firing phase, acoustic bank and primary geometry; runtime checks unique IDs"),exhaust_banks=arr(exh,1,4,"Each bank must own at least one cylinder"),resonators=arr(resonator,0,12,"Geometry-defined closed quarter-wave side branches at collectors")))
point=obj(dict(time_s=number(0,60,"Strictly increasing time; endpoints match duration"),rpm=number(300,20000,"Externally prescribed crank speed, bounded by engine redline"),throttle=number(0,1,"Commanded throttle fraction"),fuel_cut=dict(type="boolean",description="Disable heat release at subsequent ignition events"),load_nm=number(0,2000,"Opposing shaft torque in dynamic mode")))
scenario=obj(dict(schema_version={"const":1},rpm_mode={"enum":["prescribed","dynamic"],"description":"Prescribed externally controlled RPM or torque-integrated crankshaft. Dynamic mode uses first RPM as initial speed."},exhaust_solver={"enum":["waveguide","gasdynamics","gasdynamics-rk2","gasdynamics-weno"],"description":"Linear waveguide or coupled nonlinear conservative finite-volume HLLC ducts"},cell_size_m=number(.005,.12,"Target finite-volume cell size in metres; resolution and timestep checked by CFL"),duration_s=number(.1,60,"Output duration"),warmup_s=number(.1,5,"Initial state settling time not written to audio"),sample_rate={"enum":[44100,48000]},oversample={"enum":[2,4,8,16],"description":"Solver rate multiplier; 4 recommended for extreme RPM"},output_gain=number(.001,10,"Fixed gain for entire session; no automatic per-file normalization"),intake_gain=number(0,2,"Intake stem contribution"),mechanical_gain=number(0,2,"Mechanical stem contribution"),seed=integer(0,2147483646,"Deterministic turbulence seed"),timeline=arr(point,2,2048,"Linear interpolation of RPM and throttle; fuel-cut is piecewise constant")))
# Draft 2020-12 cannot refer to the length of another array directly.
# Enumerate the finite cylinder counts for both renderer generations.
def check_modes(schema):
    rules = []
    for n in range(1, 17):
        size = dict(minItems=n, maxItems=n)
        mode = dict(properties=dict(weights=size))
        mech = dict(properties=dict(modes=dict(items=mode)))
        rules.append({"if": dict(properties=dict(cylinders=size)),
                      "then": dict(properties=dict(mechanical=mech))})
    return dict(schema, allOf=rules)

save('engine.schema.json',check_modes(engine),"Engine Lab engine v1")
save('scenario.schema.json',scenario,"Engine Lab render scenario v1")

# V2 is an explicit migration. Rebuild the required lists after removing
# inactive parameters, without modifying the version-one contract.
from copy import deepcopy

def revised(base, remove=(), **changes):
    fields = deepcopy(base["properties"])
    for key in remove:
        del fields[key]
    fields.update(changes)
    return obj(fields)

rich = revised(comb, ["efficiency"], model={"const":"wiebe"},
               air_fuel_ratio={"const":13.4}, fuel_lhv_j_kg={"const":44000000},
               cycle_variation=number(0,.25,"Seeded burn duration variability"))
seat = revised(mechanical, model={"const":"modal"}, restitution={"const":.1},
               contact={"enum":["finite","fractional"]},
               stiffness_n_m=number(1e7,5e8,"Effective valve stiffness N/m for finite contact"))
bank = revised(exh, ["open_reflection","radiation_pressure_mix","radiation_source"],
               outlet_model={"const":"radiation"}, pipe_wall_model={"const":"physical"},
               jet_model={"const":"strouhal"},
               start_m=number(.05,4.9,"Distance from collector to chamber"),
               chamber_m=number(.05,4.9,"Middle section length"),
               chamber_id=number(.02,.18,"Chamber inside diameter in metres"),
               outlet_diameter_m=number(.02,.18,"Must equal bank diameter"),
               diameter_m=number(.02,.18,"Pipe ID in metres"))
v2 = revised(engine, ["turbo"], schema_version={"const":2}, combustion=rich, mechanical=seat,
             cylinders=arr(revised(cyl, fuel_trim={"const":1}),1,16,"Frozen rich mixture"),
             exhaust_banks=arr(bank,1,4,"Segmented tailpipes"),
             resonators=arr(resonator,0,0,"Reserved, must be empty"))
drive = revised(scenario, schema_version={"const":2}, exhaust_solver={"const":"gasdynamics-rk2"},
                overrun={"type":"boolean","description":"Enable overrun fuel cut"},
                overall_ratio={"anyOf":[{"const":0},number(1,25,"Engine to wheel ratio including final drive")]},
                plate_tau_s=number(.005,.5,"Plate time constant"),
                plate_slew_per_s=number(1,100,"Full travels per second"),
                dfco_enter_rpm=number(550,8000,"At least 50 rpm above resume"),
                dfco_resume_rpm=number(500,5000,"Fuel restore threshold"),
                dfco_delay_s=number(0,1,"Closed plate settling time"),
                mass_kg=number(500,3000,"Total rolling mass"),
                radius_m=number(.2,.5,"Rolling radius"),
                wheels_j=number(0,20,"Sum of wheel inertia in kg m²"),
                eta=number(.5,1,"Transmission efficiency"),
                cda=number(0,2,"Drag area in m²"),
                crr=number(0,.06,"Rolling resistance coefficient"),
                mu=number(.1,2,"Grip coefficient"),
                rear_fraction=number(.2,.8,"Static rear axle fraction"),
                height_over_wb=number(0,.35,"CG height / wheelbase"),
                timeline=arr(point,2,2048,"Smooth pedal, linear RPM/load, stepped fuel cut"))
save("engine-v2.schema.json",check_modes(v2),"Rugir coupled NA engine v2")
save("scenario-v2.schema.json",drive,"Rugir driving scenario v2")
