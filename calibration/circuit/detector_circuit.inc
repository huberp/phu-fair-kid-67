* Detector from the schematic redraw: T104 secondary, R136 shunt, bridge,
* R137 || C109 and one directly connected S102 timing capacitor. The CV
* amplifier and T104 reduce to a fitted gain, a swept peak ceiling and a swept
* source resistance. V_bias is a fitted threshold bias; R117's location is
* unconfirmed. Series-RC S102 release branches are omitted (tau >= 0.8 s).
* Linear up to a smooth n=8 knee at vmax.
B_amp src sb V = ${gain}*v(out)/pow(1 + pow(abs(${gain}*v(out))/${vmax}, 8), 0.125)
R_source src sa ${rs}
R136 sa sb 3.9k
R_float sb 0 1G
D1 sa k D_RECT
D2 sb k D_RECT
D3 0 sa D_RECT
D4 0 sb D_RECT
V_bias k cv DC ${vbias}
R137 cv 0 220k
C109 cv 0 0.1u
C_timing cv 0 ${c_timing}
* Generic silicon rectifier; the 1N538 drop is small against tens of volts.
.model D_RECT D(Is=1e-9 N=1.8 Rs=0.05 Cjo=30p)
