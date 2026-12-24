/* Tree-only scenery selection inspected against the generated source atlas.
 * IDs refer to townSceneryFrames; asset tests pin the selected frame hashes. */
static int townSceneryIsTree(unsigned frame){
 switch(frame){
 case 1:case 3:case 38:case 39:case 40:case 41:case 42:case 43:
 case 48:case 49:case 50:case 54:case 55:case 56:case 57:case 59:
 case 60:case 61:case 70:case 73:case 74:case 84:case 107:
 case 110:case 114:case 115:case 118:case 119:return 1;
 default:return 0;
 }
}
/* Native cathedral sector: retain its original composite walls/roof and SOL. */
static int townKeepsCathedral(unsigned x,unsigned z){return x<24&&z>=56;}
static int townKeepsScenery(const u16*s){return townSceneryIsTree(s[2])||townKeepsCathedral(s[0],s[1]);}

/* Original 8..87 crop: cell indices and fixed-point boundaries differ. */
static inline int townWorldCellZ(int sourceCropZ){return 79-sourceCropZ;}
static inline int townWorldZ(int sourceCropZ){return 80*256-sourceCropZ;}
