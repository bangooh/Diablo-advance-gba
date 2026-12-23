/* Fixed-point pitch. The forward vanishing point is at
 * GROUND_Y - CAMERA_FOCAL * CAMERA_PITCH_Y / (CAMERA_FOCAL_UNIT * CAMERA_PITCH_Z). */
#define CAMERA_CENTER_X 120
/* Keep the 42 degree pitch and foreground scale, with the horizon near row -40. */
#define CAMERA_FOCAL 631
#define CAMERA_FOCAL_UNIT 4
#define CAMERA_PLAYER_DEPTH 686
/* Optional town-only preview; default retains the established camera. */
#ifndef TOWN_CAMERA_DISTANCE_PERCENT
#define TOWN_CAMERA_DISTANCE_PERCENT 100
#endif
#if TOWN_CAMERA_DISTANCE_PERCENT != 100
#define CAMERA_ACTIVE_DEPTH (inTown ? CAMERA_PLAYER_DEPTH*TOWN_CAMERA_DISTANCE_PERCENT/100 : CAMERA_PLAYER_DEPTH)
#else
#define CAMERA_ACTIVE_DEPTH CAMERA_PLAYER_DEPTH
#endif
#define CAMERA_PITCH_Z 743
#define CAMERA_PITCH_Y 669
#define CAMERA_PITCH_UNIT 1000
#define GROUND_Y 102
#define VIEW_HEIGHT 112
#define VISIBILITY_TILES 5

/* Experimental 2.5D projection: depth depends on ground-forward only. */
#ifndef CAMERA_UPRIGHT_WALLS
#define CAMERA_UPRIGHT_WALLS 0
#endif
#define CAMERA_HEIGHT_DEPTH (CAMERA_UPRIGHT_WALLS?0:CAMERA_PITCH_Y)
#define CAMERA_EYE_NORM (CAMERA_PITCH_Z*CAMERA_PITCH_Z+CAMERA_PITCH_Y*CAMERA_HEIGHT_DEPTH)
#define CAMERA_EYE_BACK (CAMERA_ACTIVE_DEPTH*CAMERA_PITCH_Z*CAMERA_PITCH_UNIT/CAMERA_EYE_NORM)
#define CAMERA_EYE_HEIGHT (CAMERA_ACTIVE_DEPTH*CAMERA_PITCH_Y*CAMERA_PITCH_UNIT/CAMERA_EYE_NORM)

static inline int pitchFloor(int value){
 return (value<0?value-(CAMERA_PITCH_UNIT-1):value)/CAMERA_PITCH_UNIT;
}
static inline int cameraDepthUnclamped(int forward,int height){
 return CAMERA_ACTIVE_DEPTH+pitchFloor(forward*CAMERA_PITCH_Z-height*CAMERA_HEIGHT_DEPTH);
}
static inline int cameraDepth(int forward,int height){
 int depth=cameraDepthUnclamped(forward,height);
 return depth<64?64:depth;
}
static inline int cameraRise(int forward,int height){
 return pitchFloor(forward*CAMERA_PITCH_Y+height*CAMERA_PITCH_Z);
}
static inline int planeDenominator(int screenRise){
 return CAMERA_FOCAL*CAMERA_PITCH_Y-screenRise*CAMERA_PITCH_Z*CAMERA_FOCAL_UNIT;
}
static inline int planeForward(int screenRise,int height,int denominator){
 const int depthNumerator=(CAMERA_ACTIVE_DEPTH*CAMERA_PITCH_UNIT-height*CAMERA_HEIGHT_DEPTH)*CAMERA_FOCAL_UNIT;
 const int heightNumerator=CAMERA_FOCAL*height*CAMERA_PITCH_Z;
 /* An off-screen missile head can give the inverse projection a much larger
  * screen offset than a visible floor row. Keep the ordinary scanline path. */
 if(screenRise>=-256&&screenRise<=256)
  return divi(screenRise*depthNumerator-heightNumerator,denominator);
 return (int)(((long long)screenRise*depthNumerator-heightNumerator)/denominator);
}

static inline int cameraScreenOffset(int axis,int depth){
 return divi(CAMERA_FOCAL*axis,CAMERA_FOCAL_UNIT*depth);
}
static inline int cameraScreenOffsetRecip(int axis,int inv){
 const int unit=CAMERA_FOCAL_UNIT*65536;
 int projected=CAMERA_FOCAL*axis*inv;
 return (projected<0?projected-(unit-1):projected)/unit;
}
static inline int cameraScreenRay(int scaled){
 /* Divide before multiplying to keep distant flight-plane rays in int range. */
 /* Constant divisors compile to multiply/shift without BIOS calls. */
 int whole=scaled/CAMERA_FOCAL;
 int remainder=scaled-whole*CAMERA_FOCAL;
 return whole*CAMERA_FOCAL_UNIT+(remainder*CAMERA_FOCAL_UNIT)/CAMERA_FOCAL;
}

/* Retain pitch fractions until the final division. A truncated reciprocal
 * can move a stationary town contact point backwards as the camera advances. */
static inline int cameraTownOffset(int axis,int depth){
 long long n=(long long)CAMERA_FOCAL*axis;
 int den=CAMERA_FOCAL_UNIT*depth;
 return (int)((n<0?n-(den-1):n)/den);
}
