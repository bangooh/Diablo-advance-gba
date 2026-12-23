/* The log reads the same state as the interactions. Never advance a quest
 * from the menu, including the quests with a hand-in after completion. */
static ROM_CODE int campaignQuestItem(unsigned kind);
static ROM_CODE void questLogHint(const char *place,const char *line,const char *next){
 uiCenter(56,place,UI_GOLD);
 uiCenter(next?77:84,line,UI_WHITE);
 if(next)uiCenter(91,next,UI_WHITE);
}
static ROM_CODE void questLogObjective(unsigned q){
 static const char *const sites[16]={
  "Floor 5","Floor 9","Floor 4","Floor 8","Floor 14","Floor 16","Floor 2","Floor 4",
  "Floor 7","Floor 5","Floor 10","Floor 13","Floor 3","Floor 2","Floor 6","Floor 15"
 };
 static const char *const outcomes[16]={
  "Griswold has the rock.","Adria has seen the elixir.","Gharbad has fallen.","Zhar has fallen.",
  "Lachdanan is at peace.","Diablo has fallen.","The Butcher is dead.","The sign was delivered.",
  "Optic Amulet recovered.","Valor recovered.","Griswold has the anvil.","The Warlord has fallen.",
  "Leoric has fallen.","The water runs clear.","Guardian learned.","Lazarus has fallen."
 };
 const CampaignQuests *p=&campaignQuests;
 const char *site=sites[q];
 unsigned stage=p->stage[q]&63;
 int region=inTown?-1:dungeonFloorNumber;
 if(p->state[q]==3){
  if((q==2||q==3||q==4||q==6||q==11)&&(p->stage[q]&128))
   questLogHint(site,"Make room on the ground","for your reward.");
  else if(q==12&&stage==2)questLogHint("Leoric's Tomb","Make room on the ground","for the crown.");
  else if(q==12&&p->kingTold!=2)questLogHint("Town","Tell Ogden of Leoric's fall.",0);
  else if(q==13&&stage==2)questLogHint("Town","Return to Pepin","for your reward.");
  else if(q==15&&stage==7)questLogHint("Town","Tell Cain of Lazarus' fall.",0);
  else if(q==7&&stage==4)questLogHint(site,"Snotspill has the sign.",0);
  else questLogHint(site,outcomes[q],0);
  return;
 }
 switch(q){
 case 0:
  if(campaignQuestItem(ITEM_MAGIC_ROCK)>=0)questLogHint("Town","Give the rock to Griswold.",0);
  else questLogHint(site,"Find the Magic Rock","in the Catacombs.");
  break;
 case 1:
  if(stage<=1){
   if(campaignQuestItem(ITEM_FUNGAL_TOME)>=0)questLogHint("Town","Show the tome to Adria.",0);
   else questLogHint(site,"Find the Fungal Tome.",0);
  }else if(stage==2)questLogHint(site,"Search the mushroom patch.",0);
  else if(stage==3){
   if(campaignQuestItem(ITEM_BLACK_MUSHROOM)>=0)questLogHint("Town","Bring the Black Mushroom","to Adria.");
   else questLogHint(site,"Pick up the Black Mushroom.",0);
  }else if(stage==4)questLogHint("Dungeon","Slay a monster and","collect its brain.");
  else if(stage==5){
   if(campaignQuestItem(ITEM_BRAIN)>=0)questLogHint("Town","Bring the brain to Pepin.",0);
   else questLogHint("Dungeon","Pick up the brain","where the monster fell.");
  }else if(campaignQuestItem(ITEM_SPECTRAL_ELIXIR)>=0)questLogHint("Town","Show the elixir to Adria.",0);
  else questLogHint("Town","Pick up the elixir","near Pepin.");
  break;
 case 2:case 3:
  if(stage>=(q==2?7:3))questLogHint(site,q==2?"Defeat Gharbad.":"Defeat Zhar.",0);
  else if(stage&1)questLogHint(site,"Leave his sight, then","return and speak to him.");
  else questLogHint(site,q==2?"Speak to Gharbad.":"Speak to Zhar.",0);
  break;
 case 4:
  if(campaignQuestItem(ITEM_GOLDEN_ELIXIR)>=0)questLogHint(site,"Take the Golden Elixir","to Lachdanan.");
  else questLogHint("Floor 15","Find the Golden Elixir.",0);
  break;
 case 5:{
  unsigned mask=(region==15?spentProps:floorRecords[15].spent)&15;
  unsigned used=(mask&1)+((mask>>1)&1)+((mask>>2)&1)+(mask>>3);
  static const char *const levers[]={"Pull the four levers.","Three levers remain.","Two levers remain.","Pull the last lever.","Defeat Diablo."};
  questLogHint(site,levers[used],0);
  break;
 }
 case 6:
  if(stage)questLogHint(site,"Defeat the Butcher.",0);
  else questLogHint(site,"Find the Butcher's lair","and defeat him.");
  break;
 case 7:
  if(stage<2)questLogHint(site,"Speak to Snotspill.",0);
  else if(campaignQuestItem(ITEM_TAVERN_SIGN)>=0)questLogHint("Town or Floor 4","Give the sign to Ogden","or to Snotspill.");
  else questLogHint(site,"Open the chest and","take the tavern sign.");
  break;
 case 8:questLogHint(site,"Recover the Optic Amulet.",0);break;
 case 9:
  if(stage>=4)questLogHint(site,"Pick up Arkaine's Valor.",0);
  else if(campaignQuestItem(ITEM_BLOOD_STONE)>=0)questLogHint(site,"Place a Blood Stone","on the pedestal.");
  else questLogHint(site,stage==3?"Find the last Blood Stone.":"Find a Blood Stone.",0);
  break;
 case 10:
  if(campaignQuestItem(ITEM_ANVIL_OF_FURY)>=0)questLogHint("Town","Bring the anvil to Griswold.",0);
  else questLogHint(site,"Find the Anvil of Fury","in the Caves.");
  break;
 case 11:questLogHint(site,stage==1?"Find the Warlord of Blood.":"Defeat the Warlord.",0);break;
 case 12:
  if(region!=18)questLogHint(site,"Enter Leoric's tomb.",0);
  else if((p->kingGates&3)!=3)questLogHint("Leoric's Tomb",p->kingGates&3?"Pull the other lever.":"Pull the two levers.",0);
  else if(!(p->kingGates&4))questLogHint("Leoric's Tomb","Break the three crosses.",0);
  else questLogHint("Leoric's Tomb","Defeat the Skeleton King.",0);
  break;
 case 13:
  if(region==16)questLogHint("Water Supply","Slay every monster here.",0);
  else questLogHint(site,"Enter the passage to","the water supply.");
  break;
 case 14:
  if(region!=17)questLogHint(site,"Enter the Chamber of Bone.",0);
  else if((p->boneGates&3)!=3)questLogHint("Chamber of Bone",p->boneGates?"Pull the other lever.":"Pull the two levers.",0);
  else questLogHint("Chamber of Bone","Read the ancient tome.",0);
  break;
 case 15:
  if(stage<2)questLogHint("Town","Show the staff to Cain.",0);
  else if(region!=19)questLogHint(site,"Enter the red portal.",0);
  else if(stage>=4)questLogHint("Unholy Altar","Defeat Lazarus.",0);
  else if((p->vileGates&3)==3)questLogHint("Unholy Altar","Step into the central circle.",0);
  else questLogHint("Unholy Altar",p->vileGates&3?"Read the other book.":"Read the two books.",0);
  break;
 }
}

static ROM_CODE void drawQuestPage(void){
 uiPanel(1);
 int count=campaignQuestCount();
 unsigned cursor=(unsigned)questCursor>(unsigned)count?(unsigned)count:(unsigned)questCursor;
 if(questDetails&&cursor<(unsigned)count){
  int q=campaignQuestAt(cursor);
  if((unsigned)q<16){
   uiCenter(20,town_dialogue_quest_names[q],UI_GOLD);
   uiCenter(36,campaignQuests.state[q]==3?"Complete":"Active",UI_ACTION);
   questLogObjective(q);
   uiCenter(126,"B: back",UI_WHITE);
   return;
  }
 }
 uiCenter(20,"Quest Log",UI_GOLD);
 if(!count)uiCenter(65,"No active quests",UI_WHITE);
 else{
  /* Clamp the focus to an entry even when Close is selected. This keeps
   * the last five rows in view for exact page multiples as well. */
  int focus=cursor==(unsigned)count?count-1:(int)cursor;
  int first=focus-2;
  if(first+5>count)first=count-5;
  if(first<0)first=0;
  if(count>5){
   uiTinyNumber(180+(focus<9?4:0),21,focus+1,UI_WHITE);
   uiTinyText(188,21,"/",UI_GRAY);uiTinyNumber(192,21,count,UI_WHITE);
  }
  for(int row=first;row<count&&row<first+5;row++){
   int q=campaignQuestAt(row),y=42+(row-first)*15;
   if((unsigned)q>=16)continue;
   const char *name=town_dialogue_quest_names[q];
   uiCenter(y,name,campaignQuests.state[q]==3?UI_GOLD:UI_WHITE);
   if((unsigned)row==cursor)uiSelection(name,y);
  }
 }
 if(cursor==(unsigned)count){
  uiCenter(126,"Close quest log",UI_WHITE);uiSelection("Close quest log",126);
 }else uiCenter(126,"A: details   B: close",UI_WHITE);
}
