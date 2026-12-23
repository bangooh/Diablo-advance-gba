from pathlib import Path
import subprocess,json,hashlib
from PIL import Image,ImageDraw,ImageFont
R=Path(__file__).resolve().parent;O=Path('/tmp/Diablo-Quarter-v034');O.mkdir(exist_ok=True)
old=(R/'build/fireflight-v33.rgb').read_bytes();new=(R/'build/fireflight-v34.rgb').read_bytes();assert len(old)==len(new)==144*240*160*3
fontpath='/System/Library/Fonts/AppleSDGothicNeo.ttc';title=ImageFont.truetype(fontpath,34);label=ImageFont.truetype(fontpath,28);small=ImageFont.truetype(fontpath,23)
out=O/'Diablo-Quarter-v034-Fireflight-Comparison.mp4'
cmd=['/opt/homebrew/bin/ffmpeg','-v','error','-y','-f','rawvideo','-pix_fmt','rgb24','-s','720x1280','-r','30','-i','-','-an','-c:v','libx264','-preset','veryfast','-crf','20','-profile:v','baseline','-level:v','3.1','-pix_fmt','yuv420p','-movflags','+faststart',str(out)]
p=subprocess.Popen(cmd,stdin=subprocess.PIPE)
labels=['앞 방향','옆 방향','뒤 방향','대각선']
for i in range(144):
 im=Image.new('RGB',(720,1280),(14,14,20));d=ImageDraw.Draw(im)
 d.text((20,8),'소서러 발사체 · 세로 원근 적용',font=title,fill='white');d.text((20,55),labels[i//36]+' · 동일 입력 재생',font=label,fill=(220,220,225))
 d.text((20,98),'이전 v0.33',font=label,fill='white');d.text((20,658),'수정 v0.34 · 비행 평면에 꼬리 투영',font=label,fill=(245,213,145))
 for bank,y in [(old,144),(new,704)]:
  frame=Image.frombytes('RGB',(240,160),bank[i*115200:(i+1)*115200]);im.paste(frame.resize((720,480),Image.Resampling.NEAREST),(0,y))
 d.text((20,1200),'실제 mGBA 실행 화면 · 약 3배 느리게',font=small,fill=(200,200,210));d.text((20,1237),'불꽃 중심 유지 / 꼬리 방향·깊이·세로 압축 적용',font=small,fill=(200,200,210))
 if i==48:im.save(O/'Diablo-Quarter-v034-Fireflight-Comparison.jpg',quality=93)
 raw=im.tobytes()
 for repeat in range(3):p.stdin.write(raw)
p.stdin.close();assert p.wait()==0
info=json.loads(subprocess.check_output(['/opt/homebrew/bin/ffprobe','-v','error','-show_streams','-show_format','-of','json',str(out)],text=True));v=info['streams'][0]
assert v['codec_name']=='h264' and v['pix_fmt']=='yuv420p' and float(info['format']['duration'])==14.4
subprocess.run(['/opt/homebrew/bin/ffmpeg','-v','error','-i',str(out),'-f','null','-'],check=True)
(R/'build/fireflight-video-check.log').write_text('PASS actual old/new ROM captures; four firing directions; 720x1280 H.264 baseline/yuv420p MP4; 14.4 seconds; full decode succeeds.\n')
print('Mobile comparison video',out.stat().st_size,'bytes')
