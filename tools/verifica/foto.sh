#!/bin/sh
# Pictures of the game from written buttons, to look at screens without a console.
#   tools/verifica/foto.sh OUT "FRAME,FRAME,..." "BUTTONS" [VAR=value ...]
# e.g. tools/verifica/foto.sh /tmp/f "120,300" "0:A@30-31" PUPAZZI_LINGUA=ja PUPAZZI_RENDERER=software
# Writes OUT/fNNNNN.png (needs Pillow). The last frame asked decides how long the game runs.
. "$(dirname "$0")/comune.sh"
OUT=$(assoluto "$1"); AT=$2; IN=$3; shift 3
last=$(echo "$AT" | tr ',' '\n' | sort -n | tail -n 1)
gira "$OUT" "$HOST" "$CORE" $((last + 2)) "PUPAZZI_RENDERER=software $*" "$IN" --dump "$OUT" --at "$AT"
python3 -I - "$OUT" <<'PY'
import glob, os, sys
from PIL import Image
for f in sorted(glob.glob(sys.argv[1] + '/f*.ppm')):
    Image.open(f).save(f[:-4] + '.png'); os.remove(f)
    print(f[:-4] + '.png')
PY
