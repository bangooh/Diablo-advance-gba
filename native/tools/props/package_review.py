"""Validate compact review assets and make the review sheet/package."""
from pathlib import Path
import json,struct,zipfile
from PIL import Image,ImageDraw,ImageFont
R=Path(__file__).resolve().parents[2];P=R/'source_assets/props_review';O=R/'build/prop-review';meta=json.loads((P/'geometry.json').read_text());tex=json.loads((P/'textures.json').read_text())
# Check the persisted mesh stream, not Blender's in-memory counts alone.
for m in meta['models']:
 raw=(O/(m['name']+'.p3d')).read_bytes();magic,nv,nt=struct.unpack_from('<4sHH',raw);assert magic==b'P3D1' and nv==m['vertices'] and nt==m['triangles']
 assert len(raw)==8+nv*6+nt*13
 for i in range(nt):
  off=8+nv*6+i*13;assert max(struct.unpack_from('<3H',raw,off))<nv;assert raw[off+12]<10
for t in tex['tiles']:
 raw=(P/(t['name']+'.3bpp')).read_bytes();assert len(raw)==t['width']*t['height']*3//8
 im=Image.open(P/(t['name']+'.png')).convert('RGBA');assert len({c[:3] for c in im.getdata()})<=8
 if t['mask_bytes']:assert (P/(t['name']+'.mask')).stat().st_size==t['mask_bytes']
meta['packed_mesh_bytes']=sum((O/(m['name']+'.p3d')).stat().st_size for m in meta['models']);meta['packed_mesh_and_textures_bytes']=meta['packed_mesh_bytes']+tex['total_uncompressed_bytes'];meta['validation']='PASS: 9 mesh streams, 7 eight-colour tiles, foliage mask'
(O/'validation.json').write_text(json.dumps(meta,indent=2)+'\n')
font=ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf',24);small=ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf',17)
im=Image.new('RGB',(1200,1340),(36,39,43));d=ImageDraw.Draw(im);d.text((24,20),'TOWN PROPS / 8-COLOUR TEXTURES / REVIEW ONLY',font=font,fill='white');d.text((24,56),'Original-art surfaces + procedural low-poly meshes. Not integrated into the ROM.',font=small,fill=(170,177,185))
for i,m in enumerate(meta['models']):
 x=i%3*400;y=100+i//3*400;a=Image.open(O/(m['name']+'.png')).convert('RGBA').resize((360,360));im.paste(a,(x+20,y),a);d.text((x+20,y+350),m['name'],font=small,fill='white');d.text((x+20,y+375),str(m['triangles'])+' triangles',font=small,fill=(170,177,185))
d.text((24,1310),f'7 shared 32x32 tiles | {meta["packed_mesh_and_textures_bytes"]:,} bytes compact mesh + texture data (before runtime integration)',font=small,fill=(170,177,185));im.save(O/'Town-Props-8Color-Review.png')
# Actual size reference: 240x160 board, no claim of in-game rendering/FPS.
im=Image.new('RGB',(240,160),(36,39,43))
for i,m in enumerate(meta['models']):
 a=Image.open(O/(m['name']+'.png')).convert('RGBA').resize((48,48),Image.Resampling.NEAREST);im.paste(a,(16+i%3*80,i//3*53),a)
im.resize((960,640),Image.Resampling.NEAREST).save(O/'Town-Props-Pixel-Scale.png')
readme=f'''# 소품 8색 검수용 에셋

상태: **검수 전용. ROM에 적용하지 않았습니다.**

나무 2종, 암석 2종, 큰 상자 닫힘/열림, 배럴, 나무 상자, 그루터기 총 9종입니다.
원본 Diablo CEL/MIN 표면과 기존 승인 타일을 사용한 절차적 저폴리곤 모델이며, Meshy에서 새로 생성한 모델은 아닙니다.

- 공통 팔레트 8색, 32×32 표면 타일 7개.
- 텍스처·팔레트·나뭇잎 마스크: {tex['total_uncompressed_bytes']:,}바이트.
- P3D1 메시 9개: {meta['packed_mesh_bytes']:,}바이트.
- 위 데이터 합계: {meta['packed_mesh_and_textures_bytes']:,}바이트. **최종 ROM 증가량은 아닙니다.**
- GLB는 교환/검수용입니다. 런타임 코드는 GLB 파일을 그대로 넣지 않습니다.
- 열린 상자는 실제 내부 면과 테두리를 갖습니다. 배럴은 8각, 금속 띠는 텍스처로 표현합니다.
- 나뭇잎 나무는 3D 가지 + 원본 알파 잎 카드입니다. 잎이 없는 나무는 전부 메시입니다.
- 암석 2종은 같은 형상을 크기만 바꿨습니다. 실게임에서는 메시 하나를 재사용할 수 있습니다.
- 충돌·상자 열림·파괴·가림 규칙 및 GBA 렌더러 연결은 아직 하지 않았습니다.
- 240×160 자료는 크기 검토용 오프라인 렌더이며, 게임 스크린샷이 아닙니다. FPS는 미측정입니다.

## P3D1 포맷
리틀엔디언: magic 4바이트, 정점 수 u16, 삼각형 수 u16; 정점당 Q8 XYZ int16 3개;
삼각형당 정점 인덱스 u16 3개 + 꼭짓점별 UV u8 6개 + 재질 인덱스 u8 1개.
재질 순서는 material-order.json. .3bpp는 3비트 인덱스를 LSB-first로 저장합니다.
마스크는 픽셀당 1비트 LSB-first이며 1은 불투명입니다.

검수 승인 후에만 게임에 적용합니다.
'''
(O/'README.md').write_text(readme)
with zipfile.ZipFile(O/'Town-Props-8Color-Review.zip','w',zipfile.ZIP_DEFLATED) as z:
 for f in sorted(O.iterdir()):
  if f.suffix in ('.glb','.p3d') or f.name in ['README.md','validation.json','Town-Props-8Color-Review.png','Town-Props-Pixel-Scale.png']:z.write(f,f.name)
 for f in sorted(P.iterdir()):z.write(f,'source_assets/'+f.name)
 for f in sorted((R/'tools/props').glob('*.py')):z.write(f,'tools/'+f.name)
print(meta['validation']);print('mesh + textures',meta['packed_mesh_and_textures_bytes'])
