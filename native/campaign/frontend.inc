/* Source-equivalent DiabloUI proportional approved 7x7 font, focus42 and screen layout. */
static ROM_CODE void frontTextAt(int center,int y,const char *text,int selected){
 static const char letters[]="ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789 /:-";
 int width=0;
 for(const char*s=text;*s;s++){int i=0;while(letters[i]&&letters[i]!=*s)i++;if(letters[i])width+=nativeFrontWidths[i];}
 int x=center-width/2;
 for(;*text;text++){int i=0;while(letters[i]&&letters[i]!=*text)i++;if(!letters[i])continue;
  const u8*g=nativeFrontFont+i*NATIVE_FRONT_FONT_STRIDE*NATIVE_FRONT_FONT_HEIGHT+(selected?sizeof nativeFrontFont/2:0);
  for(int yy=0;yy<NATIVE_FRONT_FONT_HEIGHT;yy++)for(int xx=0;xx<NATIVE_FRONT_FONT_STRIDE;xx++)if(g[yy*NATIVE_FRONT_FONT_STRIDE+xx])uiPixel(x+xx,y+yy,g[yy*NATIVE_FRONT_FONT_STRIDE+xx]);
  x+=nativeFrontWidths[i];
 }
}
static ROM_CODE void frontFocus(int y,int left,int right){
 const u8*f=front_focus81[(systemUiTicks/3)&7];
 for(int yy=0;yy<10;yy++)for(int xx=0;xx<10;xx++)if(f[yy*10+xx]){
  uiPixel(left+xx,y+yy,f[yy*10+xx]);uiPixel(right+xx,y+yy,f[yy*10+xx]);
 }
}
static ROM_CODE void frontTiny(int x,int y,const char*s){
 for(unsigned pass=0;pass<2;pass++){int pen=x,offset=pass?0:1;
  for(const char*t=s;*t;t++,pen+=4)for(int yy=0;yy<5;yy++)for(int xx=0;xx<3;xx++){
   unsigned bit=4>>xx,rows=uiTinyBits(*t,yy);
   if(rows&bit)uiPixel(pen+xx+offset,y+yy+offset,!pass?91:!(yy?uiTinyBits(*t,yy-1)&bit:0)?2:!(yy<4?uiTinyBits(*t,yy+1)&bit:0)?42:10);
  }
 }
}
static ROM_CODE void frontCreditLine(int y,const char*s,unsigned color){
 int width=0;
 for(const char*t=s;*t;t++){unsigned ch=(u8)*t;if(ch<32||ch>=128)ch='?';unsigned bits=0;for(int yy=0;yy<7;yy++)bits|=town_dialogue_font[ch-32][yy];int a=0,b=7;if(!bits){a=0;b=3;}else{while(!(bits&(128>>a)))a++;while(!(bits&(128>>(b-1))))b--;}width+=b-a+1;}
 int x=(230-width)/2;
 for(;*s;s++){unsigned ch=(u8)*s;if(ch<32||ch>=128)ch='?';unsigned bits=0;for(int yy=0;yy<7;yy++)bits|=town_dialogue_font[ch-32][yy];int a=0,b=7;if(!bits){a=0;b=3;}else{while(!(bits&(128>>a)))a++;while(!(bits&(128>>(b-1))))b--;}
  for(int yy=0;yy<7;yy++)for(int xx=a;xx<b;xx++)if((town_dialogue_font[ch-32][yy]&(128>>xx))&&y+yy>=26&&y+yy<153&&x+xx-a<230)uiPixel(x+xx-a,y+yy,color);
  x+=b-a+1;
 }
}
static ROM_CODE void drawNativeTitle(void){
 unsigned frame=(systemUiTicks/3)%15;
 const unsigned*r=townFront[(titlePage==TITLE_SPLASH?0:15)+frame];
 campaignFastDecode((u8*)fb,38400,townBank+r[0],r[1]);
 if(titlePage==TITLE_SPLASH){frontTextAt(120,139,"PRESS START",1);return;}
 if(titlePage==TITLE_MAIN){
  const char*items[]={"SINGLE PLAYER","MULTI PLAYER","CREDITS","EXIT DIABLO"};
  frontTiny(5,151,"V 0.93");
  for(int i=0;i<4;i++)frontTextAt(120,76+i*16,items[i],i==menuCursor);
  frontFocus(75+menuCursor*16,43,187);return;
 }
 if(titlePage==TITLE_HERO||titlePage==TITLE_CLASS){
  unsigned cls=titlePage==TITLE_CLASS?(unsigned)menuCursor:!menuCursor&&titleSaved?(unsigned)systemSnapshot.cls:3;
  if(cls>3)cls=3;
  /* Reuse the existing second software page as suspended menu scratch.
   * Keep the source 120x48 logo resampling and original portrait panel. */
  u8*scratch=(u8*)(fb==hwPages[0]?hwPages[1]:hwPages[0]);
  campaignFastDecode(scratch,38400,townBank+townHeroChoices[cls][0],townHeroChoices[cls][1]);
  unsigned black=0;for(unsigned i=1;i<252;i++)if(!nativeFrontPalette[i]){black=i;break;}
  for(int y=0;y<48;y++)for(int x=0;x<240;x++)scratch[y*240+x]=black;
  for(unsigned y=0;y<48;y++)for(unsigned x=0;x<120;x++)scratch[y*240+x+60]=((u8*)fb)[(y*4/3)*240+45+x*5/4];
  for(unsigned i=0;i<19200;i++)fb[i]=((u16*)scratch)[i];
  frontTextAt(120,54,"SINGLE PLAYER CHARACTERS",1);
  frontTextAt(160,73,titlePage==TITLE_CLASS?"CHOOSE CLASS":"SELECT HERO",0);
  if(titlePage==TITLE_CLASS){const char*names[]={"WARRIOR","ROGUE","SORCERER"};for(int i=0;i<3;i++)frontTextAt(160,94+i*15,names[i],i==menuCursor);frontFocus(93+menuCursor*15,96,215);}
  else{if(titleSaved)frontTextAt(160,94,"SAVED HERO",!menuCursor);int y=titleSaved?112:94;frontTextAt(160,y,"NEW HERO",menuCursor||!titleSaved);frontFocus((menuCursor?y:94)-1,96,215);}
  const char*labels[]={"LEVEL","STR","MAG","DEX","VIT"};
  for(int i=0;i<5;i++){int y=i?107+i*9:104;frontTiny(19,y,labels[i]);
   if(cls==3){frontTiny(63,y,"--");continue;}
   unsigned value=i?campaignInitial[cls][i-1]:1;
   if(titlePage==TITLE_HERO&&titleSaved&&!menuCursor){const CampaignHero*h=&systemSnapshot.heroes[cls];value=i?h->stats[i-1]:h->level;}
   char v[4];int n=0;if(value>=100)v[n++]='0'+value/100;if(value>=10)v[n++]='0'+value/10%10;v[n++]='0'+value%10;v[n]=0;frontTiny(71-n*4,y,v);
  }
  frontTextAt(160,145,"B: CANCEL     A: OK",0);return;
 }
 if(titlePage==TITLE_GAME){
  const char*items[]={"LOAD GAME","NEW GAME","PREVIOUS MENU"};
  for(int i=0;i<3;i++)frontTextAt(120,76+i*19,items[i],i==menuCursor);
  frontFocus(75+menuCursor*19,43,187);return;
 }
 if(titlePage==TITLE_NEW_CONFIRM){
  const char*names[]={"NORMAL","NIGHTMARE","HELL"};
  frontTextAt(120,76,names[titleDifficulty],1);
  frontTextAt(120,94,titleKeepHero?"START NEW GAME":"CREATE NEW HERO",1);
  frontTextAt(120,110,titleKeepHero?"KEEP HERO AND ITEMS":"REPLACE SAVED HERO",0);
  frontTextAt(120,124,"RESET MAP AND SAVE",0);
  frontTextAt(120,145,"B: CANCEL     A: OK",0);return;
 }
 if(titlePage==TITLE_DIFFICULTY){
  const char*items[]={"NORMAL","NIGHTMARE","HELL"};
  frontTextAt(120,80,"SELECT DIFFICULTY",0);
  for(int i=0;i<3;i++)frontTextAt(120,100+i*14,items[i],i==menuCursor);
  frontFocus(99+menuCursor*14,43,187);frontTextAt(120,145,"B: CANCEL   A: OK",0);return;
 }
 if(titlePage==TITLE_CREDITS){
  campaignFastDecode((u8*)fb,38400,townBank+townCredits[0][0],townCredits[0][1]);
  frontTextAt(120,8,"CREDITS",1);
  for(unsigned row=0;row<10&&titleCreditScroll+row<FRONT_CREDIT_LINES;row++)frontCreditLine(30+row*12,front_credits81[titleCreditScroll+row].text,front_credits81[titleCreditScroll+row].color);
  unsigned thumb=1200/FRONT_CREDIT_LINES;if(thumb<6)thumb=6;
  unsigned top=30+(120-thumb)*titleCreditScroll/(FRONT_CREDIT_LINES-10);
  unsigned gray=1,best=~0u;for(unsigned i=1;i<252;i++){unsigned c=nativeFrontPalette[i];int r=(c&31)-6,g=(c>>5&31)-6,b=(c>>10&31)-6;unsigned d=r*r+g*g+b*b;if(d<best){best=d;gray=i;}}
  uiFill(234,30,2,120,gray);
  for(unsigned y=top;y<top+thumb;y++){uiPixel(234,y,y==top+thumb-1?22:10);uiPixel(235,y,y==top?10:22);}return;
 }
 frontTextAt(120,77,titlePage==TITLE_LINK?"MULTI PLAYER":"EXIT DIABLO",1);
 frontTextAt(120,102,titlePage==TITLE_LINK?"LINK PLAY UNAVAILABLE":"RETURN TO MAIN MENU",0);
 frontTextAt(120,141,"B: CANCEL",0);
}
