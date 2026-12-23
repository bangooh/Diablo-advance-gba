typedef unsigned char uint8_t;
#include "info_font_metrics.h"
typedef unsigned U;
typedef uint8_t B;
#define ROWS ((const B (*)[5])0x08280010)
static unsigned char glyph(B c){
 if(c>='a'&&c<='z')c-=32;
 return c<128?c:'?';
}
static void line(B *fb,int y,const B *s){
 B widths[22],chars[22];
 int n=0,total=0;
 // The two rims overhang the top rows of the panel.
 int limit=y<134?92:y<139?102:108;
 while(n<22 && s[n]){
  B c=glyph(s[n]);chars[n]=c;
  widths[n]=info_font_metrics[c]>>3;
  total+=widths[n]+1;n++;
 }
 for(int j=0;j<2&&total>limit;j++)
  for(int i=0;i<n&&total>limit;i++)if(chars[i]==' '){widths[i]--;total--;}
 // Share the remaining reduction across inter-letter gaps.
 int reduce=total>limit?total-limit:0;
 if(reduce>=n&&n){
  for(int i=0;i<n&&reduce>=n;i++)if(widths[i]==5){widths[i]--;reduce--;total--;}
 }
 int error=n/2;
 B *p=fb+y*240+121-(total-reduce+1)/2;
 for(int i=0;i<n;i++){
  U c=chars[i],left=info_font_metrics[c]&7;
  for(int row=0;row<5;row++){
   U bits=ROWS[c][row]<<left;
   if(widths[i]==4 && (info_font_metrics[c]>>3)==5)
    bits=(bits&192)|((bits&24)<<1);
   for(int x=0;x<widths[i];x++,bits<<=1){
    if(bits&128){B *q=p+240*row+x;q[241]=198;*q=168;}
   }
  }
  p+=widths[i]+1;
  error+=reduce;
  if(error>=n-1&&reduce){error-=n-1;p--;}
 }
}
void render(B *fb,const B *s,int n){
 for(int y=128;y<=157;y++){
  int x=y<134?74:y<139?69:66;
  // Native clear already covers 76..171 and restores the bottom rows.
  for(int i=x;i<76;i++)fb[240*y+i]=225;
  for(int i=172;i<242-x;i++)fb[240*y+i]=225;
 }
 for(int i=0;i<n;i++)line(fb,143-3*n+6*i,s+i*23);
}
