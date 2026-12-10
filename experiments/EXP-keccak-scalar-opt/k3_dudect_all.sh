#!/usr/bin/env bash
# k3_dudect_all.sh [MODE] — on cloudv: the full EXP-keccak-scalar-opt dudect set, in sequence.
# Launch detached so the launching shell's command line does not trip k3_dudect.sh's
# busy check: (setsid nohup experiments/EXP-keccak-scalar-opt/k3_dudect_all.sh > keccak_dudect.log 2>&1 &)
cd "$(dirname "$0")/../.."
E=experiments/EXP-keccak-scalar-opt; M=${1:-dev}
TGT=keccak $E/k3_dudect.sh "T1_SHIPPED:128,192,256 T1_KWS:128,192,256 T2_SHIPPED:128,192,256 T2_KWS:128,192,256" "$M" || exit 1
TGT=kemfsk $E/k3_dudect.sh "T1_KWS:128,192,256 T2_KWS:128,192,256" "$M"
