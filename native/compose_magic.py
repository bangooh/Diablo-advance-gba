"""Mobile H.264 showcase from the actual mGBA ROM recording, at original time."""
from pathlib import Path
import json,re,subprocess,mmap
from PIL import Image,ImageDraw,ImageFont
R=Path(__file__).resolve().parent;O=Path('/tmp/Diablo-Quarter-v036');O.mkdir(exist_ok=True)
names=['FIREBOLT','HEALING','LIGHTNING','FLASH','FIRE WALL','TOWN PORTAL','STONE CURSE','INFRAVISION','PHASING','MANA SHIELD','FIREBALL','GUARDIAN','CHAIN LIGHTNING','FLAME WAVE','NOVA','INFERNO','GOLEM','TELEPORT','APOCALYPSE','ELEMENTAL','CHARGED BOLT','HOLY BOLT','RESURRECT','TELEKINESIS','HEAL OTHER','BLOOD STAR','BONE SPIRIT']
font='/System/Library/Fonts/AppleSDGothicNeo.ttc';big=ImageFont.truetype(font,44);med=ImageFont.truetype(font,30);small=ImageFont.truetype(font,24)
video=O/'Diablo-Quarter-v036-Magic-Mobile.mp4'
p=subprocess.Popen(['/opt/homebrew/bin/ffmpeg','-y','-v','error','-f','rawvideo','-pix_fmt','rgb24','-s','720x1280','-r','20','-i','-','-an','-c:v','libx264','-preset','fast','-crf','20','-profile:v','baseline','-level','3.1','-pix_fmt','yuv420p','-movflags','+faststart',str(video)],stdin=subprocess.PIPE)
source=(R/'build/magic-showcase.rgb').open('rb');raw=mmap.mmap(source.fileno(),0,access=mmap.ACCESS_READ);stride=240*160*3
assert len(raw)==27*48*stride
for clip,name in enumerate(names):
 card=Image.new('RGB',(720,1280),'#111219');d=ImageDraw.Draw(card)
 d.text((36,58),'DIABLO QUARTER v0.36',font=med,fill='#c7ad77')
 d.text((36,125),name,font=big,fill='white');d.text((38,194),f'{clip+1:02d} / 27  ·  GBA 실제 실행',font=med,fill='#a4adb9')
 if clip in (5,22,24):
  d.text((36,830),'마을·동료 시스템 연결 전까지 사용 제한',font=med,fill='#e4bc76');d.text((36,882),'마나를 소비하지 않습니다.',font=med,fill='white')
 else:
  d.text((36,830),'원본 에셋 · 마나 소비 · 실제 충돌 판정',font=med,fill='white');d.text((36,882),'원근 강화 설정 적용',font=med,fill='#a4adb9')
 for y,t in [(990,'START : 마법 선택'),(1038,'A : 소서러 시전  /  B : 공통 시전·문 열기'),(1086,'메뉴 L/R : 마법 레벨  /  SELECT : MP 회복')]:d.text((36,y),t,font=small,fill='#a4adb9')
 d.text((36,1190),'mGBA 녹화 · 실제 속도 · 무음',font=small,fill='#697382')
 for frame in range(48):
  off=(clip*48+frame)*stride;im=Image.frombytes('RGB',(240,160),raw[off:off+stride]);canvas=card.copy();canvas.paste(im.resize((720,480),Image.Resampling.NEAREST),(0,280));p.stdin.write(canvas.tobytes())
  if clip==4 and frame==16:canvas.save(O/'Diablo-Quarter-v036-Magic-Preview.jpg',quality=94)
p.stdin.close();assert p.wait()==0;raw.close();source.close()
probe=json.loads(subprocess.check_output(['/opt/homebrew/bin/ffprobe','-v','error','-show_streams','-show_format','-of','json',str(video)],text=True));v=probe['streams'][0]
assert v['codec_name']=='h264' and v['pix_fmt']=='yuv420p' and v['width']==720 and v['height']==1280
subprocess.run(['/opt/homebrew/bin/ffmpeg','-v','error','-i',str(video),'-f','null','-'],check=True)
(R/'build/magic-video-check.log').write_text('PASS actual ROM raw recording: 27 clips × 48 frames; 720×1280 H.264 baseline/yuv420p, faststart, 20 fps\nPASS complete decoder check; duration '+probe['format']['duration']+' seconds\n')
print(video,video.stat().st_size,'bytes; full decode PASS')
