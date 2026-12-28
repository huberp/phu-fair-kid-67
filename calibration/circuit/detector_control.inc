* Control: FairchildFeedbackPath's behavioral detector without its sample
* delay. It must reproduce the C++ overshoot before circuit results count.
R_hp out hp_lp 1k
C_hp hp_lp 0 ${c_hp}
B_hp hp 0 V = v(out) - v(hp_lp)
R_lp hp det 1k
C_lp det 0 ${c_lp}
B_target target 0 V = (abs(v(det))*${scale} > ${onset}) ? min(${max_cv}, ${drive}*(abs(v(det))*${scale} - ${onset})/max(1e-9, 1 - abs(v(det))*${scale})) : 0
B_env 0 cv I = (v(target) > v(cv)) ? (v(target) - v(cv))/${attack} : (v(target) - v(cv))/${release}
C_env cv 0 1
R_env cv 0 1G
