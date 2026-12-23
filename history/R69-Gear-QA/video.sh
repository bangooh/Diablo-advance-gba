set -eu
for d in mix bow;do
 (cd "$d"
 ffmpeg -y -loglevel error -f rawvideo -pixel_format rgba -video_size 240x160 -framerate 29.86375 -i p1.raw -f rawvideo -pixel_format rgba -video_size 240x160 -framerate 29.86375 -i p2.raw -filter_complex "[0:v][1:v]hstack,scale=1440:480:flags=neighbor,format=yuv420p" -c:v libx264 -threads 3 -preset veryfast -crf 15 demo.mp4)
done
printf 'file mix/demo.mp4\nfile bow/demo.mp4\n' >reels
ffmpeg -y -loglevel error -f concat -safe 0 -i reels -c copy -movflags +faststart ../R69-Gear.mp4
