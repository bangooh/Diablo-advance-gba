/* Port prose font, proportional wrapping and four visible shop entries. */
#include "port_items/generated/town_dialogue_font.h"
#include "port_items/generated/icons.h"
static ROM_CODE unsigned townTextLine(const char*s,char line[64]){
 unsigned n=0,last=0,width=0;while(s[n]&&s[n]!='\n'&&n<63){unsigned ch=(u8)s[n];if(ch<32||ch>127)ch='?';unsigned bits=0,left=0,right=7;for(unsigned y=0;y<7;y++)bits|=town_dialogue_font[ch-32][y];if(!bits){left=0;right=3;}else{while(!(bits&(128>>left)))left++;while(!(bits&(128>>(right-1))))right--;}
  if(width+right-left>216)break;width+=right-left+1;if(s[n]==' ')last=n;n++;
 }
 if(s[n]&&s[n]!='\n'&&s[n]!=' '&&last)n=last;for(unsigned i=0;i<n;i++)line[i]=s[i];line[n]=0;while(s[n]==' '||s[n]=='\r')n++;if(s[n]=='\n')n++;return n?n:!!*s;
}


#include "port_items/generated/npc_menu_cursor.h"
static const u8 portInks[5]={171,205,252,253,254};
static ROM_CODE unsigned portInk(unsigned c){unsigned best=~0u,at=0;for(unsigned j=0;j<8;j++){unsigned v=portUiPalette[(const u8[]){171,205,252,253,254,207,175,223}[j]];int r=(v&31)-(c&31),g=(v>>5&31)-(c>>5&31),b=(v>>10&31)-(c>>10&31);unsigned d=r*r+g*g+b*b;if(d<best){best=d;at=j;}}return ((const u8[]){171,205,252,253,254,207,175,223})[at];}
static ROM_CODE unsigned portShade(unsigned ink,unsigned scale){unsigned c=portUiPalette[ink],r=(c&31)*scale/8,g=(c>>5&31)*scale/8,b=(c>>10&31)*scale/8;return portInk((r>31?31:r)|((g>31?31:g)<<5)|((b>31?31:b)<<10));}
static ROM_CODE void portText(int x,int y,const char*s,unsigned color,int dialogue){
 unsigned light=portShade(color,10),dark=portShade(color,5),shadow=0;
 if(dialogue){unsigned best=~0u;for(unsigned i=1;i<256;i++){unsigned c=inventoryPalette[i];int r=(c&31)-6,g=(c>>5&31)-6,b=(c>>10&31)-6;unsigned d=r*r+g*g+b*b;if(d<best){best=d;shadow=portUiRemap[i];}}}
 while(*s){unsigned ch=(u8)*s++;if(ch<32||ch>127)ch='?';unsigned bits=0,left=0,right=7;for(unsigned r=0;r<7;r++)bits|=town_dialogue_font[ch-32][r];if(!bits){x+=4;continue;}while(!(bits&(128>>left)))left++;while(!(bits&(128>>(right-1))))right--;if(x+(int)(right-left)>232)break;
  for(unsigned pass=0;pass<2;pass++)for(unsigned gy=0;gy<7;gy++)for(unsigned gx=left;gx<right;gx++){unsigned bit=128>>gx;if(town_dialogue_font[ch-32][gy]&bit){unsigned above=gy?town_dialogue_font[ch-32][gy-1]:0,below=town_dialogue_font[ch-32][gy+1];int px=x+gx-left+!pass,py=y+gy+!pass;if(px>=(dialogue?8:0)&&px<(dialogue?232:120)&&py>=(dialogue?8:0)&&py<(dialogue?152:128))uiPixel(px,py,!pass?shadow:!(above&bit)?light:!(below&bit)?dark:color);}}
  x+=right-left+1;
 }
}
static ROM_CODE void portCenter(int y,const char*s,unsigned color,int selected){
 int x=(240-uiTextWidth(s))/2;portText(x,y,s,portInks[color],1);if(selected){int right=x+uiTextWidth(s)+5;for(unsigned yy=0;yy<8;yy++)for(unsigned xx=0;xx<8;xx++){unsigned c=npc_menu_cursor[0][yy*8+xx];if(c){uiPixel(x-13+xx,y+yy,portUiRemap[c]);uiPixel(right+xx,y+yy,portUiRemap[c]);}}}
}
static ROM_CODE void portFrame(void){
 uiFill(0,0,240,160,127);for(unsigned ty=0;ty<20;ty++)for(unsigned tx=0;tx<30;tx++)if(!tx||tx==29||!ty||ty==19){unsigned tile=(ty==0?0:ty==19?2:1)*3+(tx==0?0:tx==29?2:1);uiBitmap(tx*8,ty*8,8,8,portStatusFrame+tile*64,0);}
}
static ROM_CODE unsigned item_name_color(const Item*it,unsigned shop){if(!it||it->kind>=ITEM_COUNT)return 0;if(shop&&(townEffects.stats[0]<(int)item_strength(it)||townEffects.stats[1]<(int)item_magic(it)||townEffects.stats[2]<item_defs[it->kind].dexterity))return 3;if(item_unique(it))return 2;return it->enchant&0x3fff?1:0;}
static const char*portSpellName(unsigned s){return s<=SPELL_MAX&&spell_defs[s].name?spell_defs[s].name:"EMPTY";}
static unsigned portSpellRequirement(unsigned s){return magicBookRequirement(s);}
static unsigned portBeltCode(unsigned k){return k>=ITEM_HEAL&&k<=ITEM_REJUV? k:k>=ITEM_FULL_HEAL&&k<=ITEM_ELIXIR_VITALITY?k-ITEM_FULL_HEAL+4:0;}
static ROM_CODE unsigned portGlyph(unsigned ch,unsigned *left){
 if(ch<32||ch>127)ch='?';unsigned bits=0,right=7;*left=0;for(unsigned y=0;y<7;y++)bits|=town_dialogue_font[ch-32][y];if(!bits)return 3;while(!(bits&(128>>*left)))(*left)++;while(!(bits&(128>>(right-1))))right--;return right-*left;
}
static ROM_CODE void portShopName(const char *text,unsigned y,unsigned color,unsigned selected){
 for(unsigned row=0;row<2&&*text;row++){unsigned n=0,last=0,width=0;while(text[n]){unsigned left,w=portGlyph((u8)text[n],&left);if(width+w>190)break;if(text[n]==' ')last=n;width+=w+1;n++;}if(text[n]&&last)n=last;if(!n)n=1;char line[64];for(unsigned i=0;i<n;i++)line[i]=text[i];line[n]=0;portCenter(y+row*10,line,color,selected&&!row);text+=n;while(*text==' ')text++;}
}
#include "port_items/generated/port_item_info.inc"
static ROM_CODE void portNumber(char*out,const char*prefix,unsigned value){unsigned n=0;while(*prefix)out[n++]=*prefix++;n+=info_uint(out+n,value);out[n]=0;}
static ROM_CODE void portScroll(unsigned visible,unsigned total,unsigned first,unsigned height){
 if(total<=visible)return;unsigned size=height*visible/total;if(size<8)size=8;if(first>total-visible)first=total-visible;unsigned thumb=32+(height-size)*first/(total-visible);
 unsigned border=portStatusFrame[64+12],edge=portStatusFrame[64+20];unsigned shadow=0,best=~0u;for(unsigned i=1;i<256;i++){unsigned c=inventoryPalette[i];int r=(c&31)-6,g=(c>>5&31)-6,b=(c>>10&31)-6;unsigned d=r*r+g*g+b*b;if(d<best){best=d;shadow=portUiRemap[i];}}uiFill(228,32,2,height,shadow);for(unsigned y=thumb;y<thumb+size;y++){uiPixel(228,y,y==thumb+size-1?edge:border);uiPixel(229,y,y==thumb?border:edge);}
}
static ROM_CODE void drawPortIcon(const Item*it,int x,int y,int w,int h){
 unsigned art=item_art_index(it);if(art>=sizeof portIcons/sizeof *portIcons)return;const unsigned*a=portIcons[art];unsigned iw=a[1]<w?a[1]:w,ih=a[2]<h?a[2]:h;uiFill(x,y,w,h,127);for(unsigned yy=0;yy<ih;yy++)for(unsigned xx=0;xx<iw;xx++){unsigned c=portIconPixels[a[0]+yy*a[1]+xx];if(c)uiPixel(x+(w-iw)/2+xx,y+(h-ih)/2+yy,portUiRemap[c]);}
}
static const char *const portNpcNames[]={"Griswold the Blacksmith","Ogden the Tavern owner","Wounded Townsman","Adria the Witch","Gillian the Barmaid","Wirt the Peg-legged boy","Pepin the Healer","Cain the Elder","Farnham the Drunk"};
static const char *const portTalkLabels[]={"Talk to Griswold","Talk to Ogden","Talk to townsman","Talk to Adria","Talk to Gillian","Talk to Wirt","Talk to Pepin","Talk to Cain","Talk to Farnham"};
static ROM_CODE void drawTownNpc(void){
 portFrame();portCenter(10,portNpcNames[townNpc],2,0);
 if(!townMenuMode){portCenter(36,"Would you like to:",2,0);for(unsigned i=0;i<townOptionCount();i++){unsigned option=townOption(i);const char*s=option==10?portTalkLabels[townNpc]:option==9?"B: Say goodbye":townOptionLabels[option];portCenter(option==9?140:townOptionCount()==2?76:52+i*16,s,option==10?1:0,i==townChoice);}return;}
 if(townMenuMode==6){unsigned n=townTopicCount(),first=(unsigned)townChoice/6*6;for(unsigned row=first;row<n&&row<first+6;row++){int q=row&&row<n-1?townTopicAt(row-1):-1;const char*label=!row?"Gossip":row==n-1?"Back":town_dialogue_quest_names[q];portCenter(44+(row-first)*14,label,0,row==(unsigned)townChoice);}portScroll(6,n,first,85);portCenter(140,"B: Back    A: View",0,0);return;}
 if(townMenuMode==4){const char*s=(const char*)asset_town_dialogue_text+town_dialogue_messages[townSpeechId].text_offset;char line[64];unsigned row=0,total=0;const char*scan=s;while(*scan){scan+=townTextLine(scan,line);total++;}if((unsigned)townSpeechRow+8>total)townSpeechRow=total>8?total-8:0;while(*s){s+=townTextLine(s,line);if(row++<(unsigned)townSpeechRow)continue;if(row>(unsigned)townSpeechRow+8)break;portText(8,32+(row-townSpeechRow-1)*12,line,208,1);}portScroll(8,total,townSpeechRow,100);portCenter(140,"B: Back",0,0);return;}
 if(townMenuMode==5){portCenter(68,"Pay 50 gold to view item?",0,0);portCenter(140,"B: Back    A: View",0,0);return;}
 char number[32];portNumber(number,"Your gold: ",purse);portCenter(124,number,2,0);
 if(townMenuMode==3){portCenter(68,townResult==SHOP_OK?"Done":townResult==SHOP_NO_GOLD?"Not enough gold":townResult==SHOP_NO_ROOM?"Not enough room":townResult==SHOP_GOLD_FULL?"Gold limit reached":"Item unavailable",0,0);portCenter(140,"B: Back",0,0);return;}
 if(townMenuMode==2){Item it;unsigned price;if(townQuote(townSlot,&it,&price)==SHOP_OK){char lines[26][64];unsigned names,total=shop_detail_format(&it,lines,&names),limit=total>5?total-5:0;if((unsigned)townSpeechRow>limit)townSpeechRow=limit;for(unsigned row=0;row<5&&row+townSpeechRow<total;row++){unsigned i=row+townSpeechRow;portCenter(36+row*12,lines[i],i<names?item_name_color(&it,1):0,0);}portScroll(5,total,townSpeechRow,64);portNumber(number,"Price: ",townQuotePrice);portCenter(108,number,0,0);}else portCenter(68,"Item unavailable",0,0);portCenter(140,townAction<VENDOR_COUNT?"B: Back    A: Buy":townAction==5?"B: Back    A: Sell":townAction==6?"B: Back    A: Repair":townAction==7?"B: Back    A: Recharge":"B: Back    A: Identify",0,0);return;}
 unsigned ordinal=0,selected=0,total=0;Item it;unsigned price;for(unsigned i=0;i<townListCount();i++)if(townQuote(i,&it,&price)==SHOP_OK){if(i==(unsigned)townSlot)selected=total;total++;}
 for(unsigned i=0;i<townListCount();i++)if(townQuote(i,&it,&price)==SHOP_OK){unsigned index=ordinal++;if(index/4!=selected/4)continue;char name[64];item_name(&it,name);portShopName(name,34+(index%4)*20,item_name_color(&it,1),i==(unsigned)townSlot);}
 if(!total)portCenter(68,"No items remain",0,0);portScroll(4,total,selected/4*4,82);portCenter(140,total?"B: Back    A: View":"B: Back",0,0);
}
