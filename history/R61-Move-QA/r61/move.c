// Only scale player travel, leaving the elapsed time sent to the other systems intact.
// The native routine advances by (distance * direction) / 64 in Q16,
// with a unit direction of 256. Limit collision probes to 1/8 map cell.
static unsigned walk(unsigned distance){return (15*distance+4)>>3;}
void manual(unsigned dt,int dx,int dz,int yaw){
 unsigned v=walk(dt);
 void (*step)(unsigned,int,int,int)=(void*)0x0802a484;
 while(v>2048){step(2048,dx,dz,yaw);v-=2048;}
 step(v,dx,dz,yaw);
}
void approach(unsigned dt,void *target){
 unsigned v=walk(dt);
 void (*step)(unsigned,void*)=(void*)0x080299c4;
 while(v>2048){step(2048,target);v-=2048;}
 step(v,target);
}
