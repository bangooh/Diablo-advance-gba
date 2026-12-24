static char info_lines[5][23];
static unsigned info_count,info_name_style;
static ROM_CODE void info_reset(void){info_count=info_name_style=0;for(unsigned i=0;i<5;i++)info_lines[i][0]=0;}
static ROM_CODE void info_add(const char *text){
    while(*text&&info_count<5){
        unsigned n=0,last=0;while(text[n]&&n<22){if(text[n]==' ')last=n;n++;}
        if(text[n]&&last)n=last;
        for(unsigned i=0;i<n;i++)info_lines[info_count][i]=text[i];
        info_lines[info_count++][n]=0;text+=n;while(*text==' ')text++;
    }
}
static ROM_CODE void info_add_name(const Item *item,const char *text){
    info_add(text);info_name_style=info_count|(item_name_color(item,0)<<3);
}
static inline unsigned info_line_color(unsigned row){return row<(info_name_style&7)?info_name_style>>3:0;}
static ROM_CODE unsigned info_uint(char *dst,unsigned value){
    char reverse[10];unsigned n=0;do{reverse[n++]=(char)('0'+value%10);value/=10;}while(value);
    for(unsigned i=0;i<n;i++)dst[i]=reverse[n-i-1];return n;
}
static ROM_CODE void info_value(const char *label,unsigned value){
    char line[48];unsigned n=0;while(*label)line[n++]=*label++;
    n+=info_uint(line+n,value);line[n]=0;info_add(line);
}
static ROM_CODE void info_range(const char *label,unsigned low,unsigned high,char separator){
    char line[48];unsigned n=0;while(*label)line[n++]=*label++;
    n+=info_uint(line+n,low);line[n++]=separator;n+=info_uint(line+n,high);line[n]=0;info_add(line);
}
static ROM_CODE  void info_affix(const Item *it,unsigned suffix){
 ItemPower a=item_power_at(it,suffix);if(a.power<0||a.power==44)return;int power=a.power,value=item_power_value(it,suffix);char line[48];unsigned n=0;
 if(power==16||power==17||power==42||power==43){info_range(power==16||power==42?"FIRE ":"LIGHTNING ",a.low,a.high,'-');return;}
 if(power==65){info_add("NO STRENGTH REQUIRED");return;}
 if(power==68){info_add("ONE HANDED");return;}
 if(power==79){info_value("ARMOR DOWN ",value);return;}
 if(power==52){info_add("HALF TRAP DAMAGE");return;}
 if(power==74){info_add("INFRAVISION");return;}
 if(power==45){info_add("THORNS 1-3 DAMAGE");return;}
 if(power==46){info_add("LOSE ALL MANA");return;}
 if(power==57){info_value("PIERCE ARMOR ",value);return;}
 if(power==62){info_add("RANDOM ARROW SPEED");return;}
 if(power==69){info_add("TRIPLE DEMON MELEE");return;}
 if(power==70){info_add("ALL RESISTANCES ZERO");return;}
 if(power==73){info_add("RANDOM LIFE STEAL");return;}
 if(power==72){info_add("SLOWLY DRAINS LIFE");return;}
 if(power==66){info_add(portSpellName(a.low));return;}
 if(power==53){info_add("KNOCKBACK");return;}
 if(power==14){info_value(value<0?"SPELL LEVEL DOWN ":"SPELL LEVEL UP ",value<0?-value:value);return;}
 if(power==38||power==39){info_value(value<0?"LIGHT RADIUS DOWN ":"LIGHT RADIUS UP ",value<0?-value:value);return;}
 if(power==37){info_add("INDESTRUCTIBLE");return;}
 if(power==35||power==36){const char *label=power==36?"DUR DOWN ":"DUR UP ";while(*label)line[n++]=*label++;n+=info_uint(line+n,value);line[n++]='%';line[n]=0;info_add(line);return;}
 if(power==15){info_value("CHARGES X",a.low);return;}
 if(power==59){info_value("HIT RECOVERY ",value);return;}
 if(power==60){info_add("FAST BLOCK");return;}
 if(power==58){info_value("ATTACK SPEED ",value);return;}
 if(power==63){info_range("DAMAGE ",a.low,a.high,'-');return;}
 if(power==64){info_value("DURABILITY ",a.low);return;}
 if(power==75){info_value("BASE ARMOR ",value);return;}
 const char *label=power==29||power==30?"TAKE DAMAGE ":power==55?"MANA STEAL ":power==56?"LIFE STEAL ":power<=1?"HIT ":power<=5?"DAMAGE ":power<=7?"ARMOR ":power==8?"FIRE RES ":power==9?"LIGHT RES ":power==10?"MAGIC RES ":power==11?"ALL RES ":power<=20?"STRENGTH ":power<=22?"MAGIC ":power<=24?"DEXTERITY ":power<=26?"VITALITY ":power<=28?"ALL STATS ":power<=32?"LIFE ":power<=34?"MANA ":"DAMAGE ";
 if(power==4||power==5){label="HIT ";while(*label)line[n++]=*label++;int hit=item_affix_secondary(it,suffix);if(hit<0)line[n++]='-';n+=info_uint(line+n,hit<0?-hit:hit);label=" DMG ";while(*label)line[n++]=*label++;if(value<0)line[n++]='-';n+=info_uint(line+n,value<0?-value:value);line[n++]='%';}
 else{while(*label)line[n++]=*label++;label=value<0?"DOWN ":"UP ";while(*label)line[n++]=*label++;n+=info_uint(line+n,value<0?-value:value);if(power<=11||power==55||power==56)line[n++]='%';}
 line[n]=0;info_add(line);
}
static ROM_CODE void info_item(const Item *item,int detail){
    if(!item||item->kind>=ITEM_COUNT)return;
    const ItemDef *d=&item_defs[item->kind];
    if(item->kind==ITEM_GOLD){char line[32];unsigned n=info_uint(line,item_gold_amount(item));const char *tail=" GOLD PIECES";while(*tail)line[n++]=*tail++;line[n]=0;info_add(line);return;}
    if(item->kind==ITEM_SCROLL_IDENTIFY){info_add("SCROLL OF IDENTIFY");if(detail){info_add("CHOOSE AN UNKNOWN ITEM");if(detail==1)info_add("R: USE");}return;}
    if(item->enchant&&item_is_staff(item)&&item_spell(item)&&!item_unique(item)){
        char title[64];const ItemAffix *pre=item_affix(item,0);
        if(item_unique(item)){item_name(item,title);info_add_name(item,title);}else if(!item_unidentified(item)&&pre){unsigned n=0;const char *p=pre->name;while(*p&&n<15){char c=*p++;if(c!='\'')title[n++]=c>='a'&&c<='z'?c-32:c;}const char *tail=" STAFF";while(*tail)title[n++]=*tail++;title[n]=0;info_add_name(item,title);}else info_add_name(item,d->name);
        info_add_name(item,portSpellName(item_spell(item)));if(!detail)return;
        info_range("CHARGES: ",item->charges,item->max_charges,'/');
        if(item_unidentified(item)){info_add("NOT IDENTIFIED");info_add(detail==2?"IDENTIFY TO REVEAL":"USE IDENTIFY SCROLL");return;}
        char line[32];unsigned n=0;const char *p="DMG ";while(*p)line[n++]=*p++;n+=info_uint(line+n,item_weapon_low(item));line[n++]='-';n+=info_uint(line+n,item_weapon_high(item));p=" MAG ";while(*p)line[n++]=*p++;n+=info_uint(line+n,item_magic(item));line[n]=0;info_add(line);info_affix(item,0);return;
    }
    if(item->enchant){
        char title[64];item_name(item,title);info_add_name(item,title);if(!detail)return;
        if(item_unidentified(item)){info_add("NOT IDENTIFIED");info_add(detail==2?"IDENTIFY TO REVEAL":"USE IDENTIFY SCROLL");return;}
        if(item_unique(item)){info_add("UNIQUE ITEM");if(item_max_durability(item)==ITEM_INDESTRUCTIBLE)info_add("INDESTRUCTIBLE");else info_range("DUR: ",item_durability(item),item_max_durability(item),'/');info_add("EFFECTS ON LEFT");return;}
        if(d->durability){char line[40];unsigned n=0;line[n++]=d->slot==EQUIP_HAND?'D':'A';line[n++]=' ';int value=d->slot==EQUIP_HAND?(int)item_weapon_low(item):item_ac(item);if(value<0)line[n++]='-';n+=info_uint(line+n,value<0?-value:value);if(d->slot==EQUIP_HAND){line[n++]='-';n+=info_uint(line+n,item_weapon_high(item));}const char *tail=item_max_durability(item)==ITEM_INDESTRUCTIBLE?" INDESTRUCTIBLE":" DUR ";while(*tail)line[n++]=*tail++;if(item_max_durability(item)!=ITEM_INDESTRUCTIBLE){n+=info_uint(line+n,item_durability(item));line[n++]='/';n+=info_uint(line+n,item_max_durability(item));}line[n]=0;info_add(line);}else{int ac=item_ac(item);info_value(ac<0?"ARMOR: -":"ARMOR: ",ac<0?-ac:ac);}
        for(unsigned k=0;k<2;k++)info_affix(item,k);return;
    }
    if(item_is_spell(item)){char label[64];item_name(item,label);info_add_name(item,label);if(detail){if(!item_scroll(item))info_value("REQUIRES MAGIC: ",portSpellRequirement(item_spell(item)));info_add(detail==2?(item_scroll(item)?"ONE USE SPELL":"LEARN OR IMPROVE SPELL"):"R: USE");}return;}
    if(item->kind>=ITEM_ELIXIR_STRENGTH&&item->kind<=ITEM_ELIXIR_VITALITY){
        info_add_name(item,d->name);if(detail){info_add("PERMANENT +1 STAT");if(detail==1)info_add("R: USE");}return;
    }
    if(portBeltCode(item->kind)){info_add_name(item,d->name);if(detail==1)info_add("R: USE");return;}
    if(item->kind==ITEM_SPECTRAL_ELIXIR){info_add_name(item,d->name);if(detail){info_add("PERMANENT +3 ALL STATS");if(detail==1)info_add("R: USE");}return;}
    if(item_is_staff(item)&&item_spell(item)){
        /* At most two name lines, leaving three for charges/damage/requirements. */
        char title[32];unsigned len=0;const char *name=d->name;while(*name&&len<28)title[len++]=*name++;title[len++]=' ';title[len++]='O';title[len++]='F';title[len]=0;
        info_add_name(item,title);info_add_name(item,portSpellName(item_spell(item)));if(!detail)return;
        info_range("CHARGES: ",item->charges,item->max_charges,'/');
        char stats[32];unsigned m=0;const char *part="DMG ";while(*part)stats[m++]=*part++;m+=info_uint(stats+m,item_weapon_low(item));stats[m++]='-';m+=info_uint(stats+m,item_weapon_high(item));part=" DUR ";while(*part)stats[m++]=*part++;m+=info_uint(stats+m,item_durability(item));stats[m++]='/';m+=info_uint(stats+m,item_max_durability(item));stats[m]=0;info_add(stats);
        char line[32];unsigned n=0;const char *label="REQ ";while(*label)line[n++]=*label++;
        if(item_strength(item)){n+=info_uint(line+n,item_strength(item));label=" STR ";while(*label)line[n++]=*label++;}
        n+=info_uint(line+n,item_magic(item));label=" MAG";while(*label)line[n++]=*label++;line[n]=0;info_add(line);return;
    }
    info_add_name(item,d->name);if(!detail)return;
    if(d->slot==EQUIP_HAND)info_range("DAMAGE: ",item_weapon_low(item),item_weapon_high(item),'-');
    else if(d->ac_high){int ac=item_ac(item);info_value(ac<0?"ARMOR: -":"ARMOR: ",ac<0?-ac:ac);}
    if(item_max_durability(item)==ITEM_INDESTRUCTIBLE)info_add("INDESTRUCTIBLE");else if(d->durability)info_range("DUR: ",item_durability(item),item_max_durability(item),'/');
    if(item_strength(item)||d->magic||d->dexterity){
        unsigned first=1;const unsigned values[3]={item_strength(item),d->magic,d->dexterity};const char *names[3]={" STR"," MAG"," DEX"};
        for(unsigned i=0;i<3;i++)if(values[i]){char line[32];unsigned n=0;const char *label=first?"REQUIRED: ":"";while(*label)line[n++]=*label++;n+=info_uint(line+n,values[i]);label=names[i];while(*label)line[n++]=*label++;line[n]=0;info_add(line);first=0;}

    }
}
static ROM_CODE unsigned quick_tiny_bits(unsigned ch,unsigned y){
 if(ch>='a'&&ch<='z')ch-=32;
 if(ch=='(')return y==0||y==4?1:2;
 if(ch==')')return y==0||y==4?4:2;
 if(ch=='-')return y==2?7:0;
 if(ch=='/')return y<2?1:y==2?2:4;
 if(ch=='.')return y==4?2:0;
 if(ch==',')return y==3?2:y==4?4:0;
 if(ch=='?'){static const uint8_t question[5]={6,1,2,0,2};return question[y];}
 if(ch=='%'){static const uint8_t percent[5]={5,1,2,4,5};return percent[y];}
 unsigned i=ch>='A'&&ch<='Z'?ch-'A'+12:ch>='0'&&ch<='9'?ch-'0'+1:ch==':'?11:0;
 return portTinyFont[i*5+y];
}
static ROM_CODE unsigned shop_detail_collect(char text[26][64],unsigned count){
 for(unsigned row=0;row<info_count&&count<24;row++,count++){
  unsigned n=0;do{text[count][n]=info_lines[row][n];}while(info_lines[row][n++]);
 }
 return count;
}
static ROM_CODE  unsigned shop_detail_format(const Item *item,char text[26][64],unsigned *name_rows){
 const ItemDef *d=&item_defs[item->kind];unsigned count=0;
 char name[64];item_name(item,name);const char *at=name;
 /* The detail canvas is 216px wide; the bottom-panel 22-character split
  * is unrelated to this layout. Preserve whole words only when necessary. */
 while(*at&&count<3){
  unsigned n=0,last=0,width=0;
  while(at[n]){unsigned left,w=portGlyph((uint8_t)at[n],&left);if(width+w>216)break;if(at[n]==' ')last=n;width+=w+1;n++;}
  if(at[n]&&last)n=last;if(!n)n=1;
  for(unsigned i=0;i<n;i++)text[count][i]=at[i];text[count++][n]=0;
  at+=n;while(*at==' ')at++;
 }
 *name_rows=count;
 if(d->slot>=EQUIP_COUNT||item_unidentified(item)){
  info_reset();info_item(item,2);unsigned skip=info_name_style&7;
  for(unsigned row=skip;row<info_count&&count<24;row++,count++){
   unsigned n=0;do{text[count][n]=info_lines[row][n];}while(info_lines[row][n++]);
  }
  return count;
 }
 info_reset();
 if(d->slot==EQUIP_HAND)info_range("DAMAGE: ",item_weapon_low(item),item_weapon_high(item),'-');
 else if(d->ac_high||item_ac(item)){int ac=item_ac(item);info_value(ac<0?"ARMOR: -":"ARMOR: ",ac<0?-ac:ac);}
 count=shop_detail_collect(text,count);info_reset();
 if(item_max_durability(item)==ITEM_INDESTRUCTIBLE)info_add("INDESTRUCTIBLE");
 else if(d->durability)info_range("DURABILITY: ",item_durability(item),item_max_durability(item),'/');
 count=shop_detail_collect(text,count);info_reset();
 if(item_is_staff(item)&&item_spell(item))info_range("CHARGES: ",item->charges,item->max_charges,'/');
 count=shop_detail_collect(text,count);
 for(unsigned i=0;i<item_power_count(item);i++){info_reset();info_affix(item,i);count=shop_detail_collect(text,count);}
 info_reset();
 if(item_strength(item))info_value("REQUIRED STRENGTH: ",item_strength(item));
 if(item_magic(item))info_value("REQUIRED MAGIC: ",item_magic(item));
 if(d->dexterity)info_value("REQUIRED DEXTERITY: ",d->dexterity);
 return shop_detail_collect(text,count);
}
static ROM_CODE  unsigned inventory_detail_add(char lines[24][24],unsigned count,const char *s,unsigned width){
 while(*s&&count<24){unsigned n=0,last=0;while(s[n]&&n<width){if(s[n]==' ')last=n;n++;}if(s[n]&&last)n=last;
  for(unsigned i=0;i<n;i++)lines[count][i]=s[i];lines[count++][n]=0;s+=n;while(*s==' ')s++;
 }return count;
}
static ROM_CODE  unsigned inventory_unique_format(const Item *it,char lines[24][24],unsigned width,unsigned *names){
 char saved[5][23],name[64];unsigned saved_count=info_count,saved_style=info_name_style,count=0;
 for(unsigned i=0;i<sizeof(saved);i++)((char*)saved)[i]=((char*)info_lines)[i];
 item_name(it,name);count=inventory_detail_add(lines,count,name,width);*names=count;
 if(item_unidentified(it))count=inventory_detail_add(lines,count,"NOT IDENTIFIED",width);
 else for(unsigned i=0;i<item_power_count(it);i++){info_reset();info_affix(it,i);
  for(unsigned row=0;row<info_count;row++)count=inventory_detail_add(lines,count,info_lines[row],width);
 }
 for(unsigned i=0;i<sizeof(saved);i++)((char*)info_lines)[i]=((char*)saved)[i];info_count=saved_count;info_name_style=saved_style;return count;
}
