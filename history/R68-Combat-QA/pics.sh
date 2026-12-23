for n in "$@"; do for i in 0 1; do convert -size 240x160 -depth 8 rgba:shots/$n-$i.rgb -alpha off $i.png;done; convert 0.png 1.png +append $n.png; done
