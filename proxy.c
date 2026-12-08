/* Portal1VR Portal1 Alpha4: experimental dual-view stereo and 6DoF tracking. */
typedef unsigned long DWORD;
typedef long LONG;
typedef void *HANDLE;
typedef void *HMODULE;
#define WINAPI __stdcall
#define API __declspec(dllimport)
API unsigned int WINAPI GetSystemDirectoryA(char *,unsigned int);
API HMODULE WINAPI LoadLibraryA(const char *);
API void *WINAPI GetProcAddress(HMODULE,const char *);
API HMODULE WINAPI GetModuleHandleA(const char *);
API DWORD WINAPI GetModuleFileNameA(HMODULE,char *,DWORD);
API HANDLE WINAPI CreateFileA(const char *,DWORD,DWORD,void *,DWORD,DWORD,HANDLE);
API int WINAPI WriteFile(HANDLE,const void *,DWORD,DWORD *,void *);
API int WINAPI CloseHandle(HANDLE);
API LONG WINAPI InterlockedCompareExchange(volatile LONG *,LONG,LONG);
API LONG WINAPI InterlockedExchange(volatile LONG *,LONG);
API void WINAPI Sleep(DWORD);
static HMODULE real_d3d, self;
static volatile LONG init_state, probe_state;
static unsigned len(const char *s){unsigned i=0; while(s[i])++i; return i;}
static int append(char *b,unsigned n,const char *s){unsigned i=len(b),j=len(s); if(i+j>=n)return 0; for(unsigned k=0;k<=j;++k)b[i+k]=s[k]; return 1;}
static int adjacent(HMODULE h,char *b,unsigned n,const char *file){DWORD k=GetModuleFileNameA(h,b,n); if(!k||k>=n)return 0; while(k&&b[k-1]!='\\'&&b[k-1]!='/')--k; if(!k)return 0; b[k]=0; return append(b,n,file);}
static void log_line(const char *s){char p[1024]; DWORD written; if(!adjacent(0,p,sizeof(p),"Portal1VR_probe.log"))return; HANDLE f=CreateFileA(p,4,3,0,4,128,0); if(f==(HANDLE)-1)return; WriteFile(f,s,len(s),&written,0); WriteFile(f,"\r\n",2,&written,0); CloseHandle(f);}
static HMODULE system_d3d(void){if(InterlockedCompareExchange(&init_state,1,0)==0){char p[1024]; unsigned n=GetSystemDirectoryA(p,sizeof(p)); if(n&&n<sizeof(p)&&append(p,sizeof(p),"\\d3d9.dll"))real_d3d=LoadLibraryA(p); if(real_d3d==self)real_d3d=0; log_line(real_d3d?"System d3d9.dll loaded":"ERROR: could not load system d3d9.dll"); InterlockedExchange(&init_state,2);}else while(InterlockedCompareExchange(&init_state,2,2)!=2)Sleep(1); return real_d3d;}
static void inspect_modules(void){const char *names[]={"engine.dll","client.dll","server.dll","materialsystem.dll","shaderapidx9.dll","vgui2.dll","vguimatsurface.dll","inputsystem.dll","tier0.dll","vstdlib.dll"}; for(unsigned i=0;i<sizeof(names)/sizeof(names[0]);++i){char b[128]="Module: "; append(b,sizeof(b),names[i]); HMODULE h=GetModuleHandleA(names[i]); append(b,sizeof(b),h?(GetProcAddress(h,"CreateInterface")?" loaded; CreateInterface exported":" loaded; no CreateInterface export"):" not loaded yet"); log_line(b);}}
typedef unsigned U; typedef long HR;
#define V(o,i,t) ((t)(*(void ***)(o))[i])
#define BAD(x) ((x)<0)
typedef HR (WINAPI *ReleaseFn)(void *);
static void release(void *o){if(o)V(o,2,ReleaseFn)(o);}
static void lognum(const char *s,U n){char b[128]={0}; char h[11]="0x00000000"; const char *digits="0123456789ABCDEF";for(int i=0;i<8;i++)h[9-i]=digits[(n>>(4*i))&15];append(b,sizeof(b),s);append(b,sizeof(b),h);log_line(b);}
static void **comp,**sys; static void *dev11,*ctx11,*tex11,*tex_right; static U tw,th,tf; static int vr_attempt,frame_logged; static const char *last_failure; static HR last_error; static volatile LONG busy;
typedef void *(__cdecl *InterfaceFn)(const char *,int *);
static int start_vr(void){if(vr_attempt)return comp!=0;vr_attempt=1;char p[1024];if(!adjacent(self,p,sizeof(p),"openvr_api.dll"))return 0;HMODULE v=LoadLibraryA(p);if(!v){log_line("ERROR: openvr_api.dll missing");return 0;}typedef U (__cdecl *InitFn)(int *,int,const char *);InitFn init=(InitFn)GetProcAddress(v,"VR_InitInternal2");InterfaceFn iface=(InterfaceFn)GetProcAddress(v,"VR_GetGenericInterface");if(!init||!iface){log_line("ERROR: OpenVR exports missing");return 0;}int e=0;init(&e,1,0);if(e){lognum("VR init error: ",e);return 0;}sys=(void **)iface("FnTable:IVRSystem_022",&e);if(e||!sys){lognum("VR system error: ",e);return 0;}comp=(void **)iface("FnTable:IVRCompositor_028",&e);if(e||!comp){comp=0;lognum("VR compositor error: ",e);return 0;}((void (WINAPI *)(int))comp[0])(1);log_line("Portal1 Alpha4: persistent OpenVR scene initialized (standing tracking space)");return 1;}
typedef struct {U a;unsigned short b,c;unsigned char d[8];} GUIDX;
static int start_d3d11(void){
 if(dev11)return 1;
 HMODULE m=LoadLibraryA("d3d11.dll"),x=LoadLibraryA("dxgi.dll"); if(!m||!x)return 0;
 typedef HR (WINAPI *Create11)(void *,U,HMODULE,U,const U *,U,U,void **,U *,void **);
 typedef HR (WINAPI *FactoryFn)(const GUIDX *,void **);typedef HR (WINAPI *EnumFn)(void *,U,void **);
 Create11 create=(Create11)GetProcAddress(m,"D3D11CreateDevice");FactoryFn factory=(FactoryFn)GetProcAddress(x,"CreateDXGIFactory1");
 if(!create||!factory){log_line("ERROR: DXGI 1.1 or D3D11 export missing");return 0;}
 int adapterIndex=-1;((void (WINAPI *)(int *))sys[7])(&adapterIndex);lognum("VR DXGI adapter index: ",adapterIndex);
 void *f=0,*adapter=0; GUIDX iid={0x770aae78,0xf26f,0x4dba,{0xa8,0x29,0x25,0x3c,0x83,0xd1,0xb3,0x87}};
 HR hr=factory(&iid,&f);if(BAD(hr)||!f){lognum("CreateDXGIFactory1 failed: ",hr);return 0;}
 log_line("DXGI 1.1 factory created before D3D11 device");
 if(adapterIndex>=0){hr=V(f,12,EnumFn)(f,(U)adapterIndex,&adapter);if(BAD(hr)||!adapter){lognum("EnumAdapters1 failed: ",hr);release(f);return 0;}}
 hr=create(adapter,adapter?0:1,0,0x20,0,0,7,&dev11,0,&ctx11);release(adapter);release(f);
 if(BAD(hr)){lognum("D3D11CreateDevice failed: ",hr);dev11=0;ctx11=0;return 0;}
 log_line("D3D11 upload device created");return 1;
}
static unsigned char *rgba;static U rgba_size;
static int reserve_rgba(U n){
 if(rgba&&rgba_size>=n)return 1;
 typedef void *(WINAPI *Alloc)(void *,U,U,U);typedef int (WINAPI *Free)(void *,U,U);
 HMODULE k=GetModuleHandleA("kernel32.dll");Alloc alloc=(Alloc)GetProcAddress(k,"VirtualAlloc");Free freefn=(Free)GetProcAddress(k,"VirtualFree");
 if(!alloc||!freefn)return 0;void *next=alloc(0,n,0x3000,4);if(!next)return 0;
 if(rgba)freefn(rgba,0,0x8000);rgba=next;rgba_size=n;return 1;
}
typedef struct {U format,type,usage,pool,multi,quality,w,h;} SurfDesc;
typedef struct {int pitch;void *bits;} Locked;
typedef struct {U w,h,mips,array,format,count,quality,usage,bind,cpu,misc;} TexDesc;
typedef struct {void *handle;int type,color;} VRTexture;
typedef struct {float u0,v0,u1,v1;} VRBounds;
typedef HR (WINAPI *GetBB)(void *,U,U,U,void **);
typedef HR (WINAPI *GetDesc)(void *,SurfDesc *);
typedef HR (WINAPI *CreateRT)(void *,U,U,U,U,U,int,void **,void *);
typedef HR (WINAPI *CreateOff)(void *,U,U,U,U,void **,void *);
typedef HR (WINAPI *CopyRT)(void *,void *,void *);
typedef HR (WINAPI *Stretch)(void *,void *,void *,void *,void *,U);
typedef HR (WINAPI *Lock)(void *,Locked *,void *,U);
typedef HR (WINAPI *Unlock)(void *);
typedef HR (WINAPI *CreateTex)(void *,const TexDesc *,const void *,void **);
typedef void (WINAPI *Update)(void *,void *,U,const void *,const void *,U,U);
/* OpenVR x86 tracked pose layout: 48-byte matrix, 24-byte velocities,
   4-byte result, two bools and padding. */
typedef struct {float m[3][4];float velocity[3],angular[3];int result;unsigned char valid,connected,pad[2];} Pose;
typedef char pose_size_check[sizeof(Pose)==80?1:-1];
/* Portal 1 ClientModePortalNormal::OverrideView slot 17; origin +0x40, angles +0x4c. */
static DWORD owner_thread;
static DWORD current_thread(void){typedef DWORD (WINAPI *Fn)(void);Fn f=(Fn)GetProcAddress(GetModuleHandleA("kernel32.dll"),"GetCurrentThreadId");return f?f():0;}
static void set_owner(void *window){typedef DWORD (WINAPI *Fn)(void *,DWORD *);HMODULE u=GetModuleHandleA("user32.dll");Fn f=u?(Fn)GetProcAddress(u,"GetWindowThreadProcessId"):0;owner_thread=(window&&f)?f(window,0):current_thread();}
static int patch(void **slot,void *hook);
static int p1_image(unsigned char *b,U stamp,U size){
 if(!b||*(unsigned short *)b!=0x5a4d)return 0;
 U n=*(U *)(b+0x3c);return n>=64&&n<4096&&*(U *)(b+n)==0x4550&&*(unsigned short *)(b+n+4)==0x14c&&*(U *)(b+n+8)==stamp&&*(U *)(b+n+0x50)==size;
}
static int p1_client(unsigned char *b){return p1_image(b,0x68362d89,0x5d6000);}

static float angle(float y,float x){float r;__asm__ volatile("fpatan" : "=t"(r) : "0"(x),"u"(y) : "st(1)");return r*57.29577951308232f;}
static float root(float x){float r;__asm__ volatile("fsqrt" : "=t"(r) : "0"(x));return r;}
static float wrap(float x){while(x>180)x-=360;while(x< -180)x+=360;return x;}
static float absf(float x){return x<0?-x:x;}
static int finitef(float x){union{float f;U i;}u;u.f=x;return (u.i&0x7f800000)!=0x7f800000;}
static void logfloat(const char *s,float f){union{float f;U i;}u;u.f=f;lognum(s,u.i);}
#include "head_smoothing.h"
#include "head_gain.h"
#include "pose6.h"
static float sine(float a){float r=a*0.0174532925199433f;__asm__ volatile("fsin":"=t"(r):"0"(r));return r;}
static float cosine(float a){float r=a*0.0174532925199433f;__asm__ volatile("fcos":"=t"(r):"0"(r));return r;}
#include "camera_orientation.h"
static HeadFilter head_filter;
static HeadGain head_gain;
static U rotation_gain=100;
static U head_tau=0,position_enabled=1,units_per_meter=39,prediction_ms=11;
static int head_configured;
static U upright_portal_view=1, horizon_lock=0, late_camera=1, pole_safe=1;
static U late_pose_refresh=0,submit_render_pose=1,head_prediction_ms=0,steady_head_enabled=1;
#include "steady_head.h"
static SteadyHead steady_head;
#include "micro_jitter.h"
static MicroJitter micro_jitter;
static U no_bob=1,micro_tau=0,micro_count;
static U disable_mouse_look=1;
#include "continuous_head.h"
static ContinuousHead continuous_head;
static U continuous_tau=0,continuous_limit=15,continuous_count;
static U compositor_sync=1;
#include "frame_pacing.h"
static FramePacing pacing;
static void record_frame_interval(void);
static U rejected_head_samples;
#include "comfort_tracking.h"
#include "level_tracking.h"
#include "pole_tracking.h"
static PoleTracking pole_tracking;
static volatile LONG camera_lock;
typedef struct {float angles[3],origin[3],m[3][4],reference[3][4],center,base;DWORD stamp;int valid,pose_valid;} CameraSample;
static CameraSample camera_sample;
static volatile LONG rendered_pose_lock;
static struct {float m[3][4];DWORD stamp,thread;int valid;} rendered_pose;
static U late_refresh_count,tagged_count,untagged_count,mono_peak_ms;
static int pose_submit_failed;
typedef struct {VRTexture texture;float m[3][4];} VRTexturePose;
typedef char texture_pose_size_check[sizeof(VRTexturePose)==60?1:-1];
static U hands_enabled=1,buttons_enabled=1,aim_enabled=1,move_enabled=1;
static U right_grip_blue=1,grab_enabled=1,jump_enabled=1,crouch_enabled=1;
static U grab_aim_enabled=1;
static U carry_follow=1,carry_scale=100,carry_limit_cm=65;
static U snap_degrees=45,reticle_enabled=1,reticle_distance_cm=250;
static int right_stick_axis=-1;
static U snap_threshold=55;
static float snap_offset;
#include "snap_turn.h"
#include "aim_hud.h"
static volatile LONG reticle_lock;
static struct {float point[3];DWORD stamp;int valid;} reticle_sample;
typedef struct {float u,v;DWORD stamp;int valid;} AimMarker;
static AimMarker mono_marker,eye_marker[2];
static volatile LONG marker_lock;
static int stick_axis_override=-1;static U stick_deadzone=25;
static int gun_pitch_offset=0;
static U gun_reach_percent=70, gun_setback_cm=8;
#include "gun_reach.h"
#include "gun_pose_hold.h"
static U gun_hold=1;
static GunPoseHold gun_pose;
static PoleTracking gun_pole;
static void clear_gun_pose(void){gun_pose_clear(&gun_pose);gun_pole.ready=0;}
static U stereo_enabled=1,ipd_override_mm=0,eye_scale=70;
static U mono_scale=65,mono_w,mono_h,mono_format,mono_multi,mono_src_w,mono_src_h,mono_quality,mono_tex_w,mono_tex_h;
static void *mono_resolve,*mono_scaled,*mono_cpu;
static int mono_scale_failed;
static U mono_success,mono_copy_ms,mono_wait_ms;
#include "capture_scale.h"
static void reset_mono_cache(void){
 release(mono_resolve);release(mono_scaled);release(mono_cpu);
 mono_resolve=mono_scaled=mono_cpu=0;mono_w=mono_h=mono_format=mono_multi=mono_src_w=mono_src_h=mono_quality=0;mono_scale_failed=0;
}

static void *active_device,*eye_surface[2],*eye_cpu[2],*eye_tex[2];
static U eye_w,eye_h,eye_format;
static U pairs_captured,pairs_submitted,pairs_stale,thread_misses;
static volatile LONG present_thread;
static DWORD pair_thread,last_stereo_ms;
static U consecutive_stale;
#include "stereo_watchdog.h"
static volatile LONG stereo_failed;
static int stereo_pair,stereo_in_render,stereo_submitted;
static void drop_pair(void){stereo_pair=0;pair_thread=0;}
static void reset_eye_cache(void){
 drop_pair();for(int e=0;e<2;e++){release(eye_surface[e]);release(eye_cpu[e]);release(eye_tex[e]);eye_surface[e]=eye_cpu[e]=eye_tex[e]=0;}
 eye_w=eye_h=eye_format=0;
}

static void configure_head(void){
 if(head_configured)return;head_configured=1;
 typedef U (WINAPI *ReadInt)(const char *,const char *,int,const char *);
 ReadInt read=(ReadInt)GetProcAddress(GetModuleHandleA("kernel32.dll"),"GetPrivateProfileIntA");
 char path[1024];if(read&&adjacent(self,path,sizeof(path),"Portal1VR.ini")){head_tau=read("HeadTracking","SmoothingMs",0,path);rotation_gain=read("HeadTracking","RotationGainPercent",100,path);position_enabled=read("HeadTracking","PositionEnabled",1,path);units_per_meter=read("HeadTracking","UnitsPerMeter",39,path);prediction_ms=read("HeadTracking","PredictionMs",11,path);upright_portal_view=read("HeadTracking","UprightPortalView",1,path)!=0;horizon_lock=read("HeadTracking","HorizonLock",0,path)!=0;late_camera=read("HeadTracking","LateCameraCorrection",1,path)!=0;pole_safe=read("HeadTracking","PoleSafeTracking",1,path)!=0;}
 if(read&&adjacent(self,path,sizeof(path),"Portal1VR.ini")){late_pose_refresh=read("HeadTracking","LatePoseRefresh",0,path)!=0;head_prediction_ms=read("HeadTracking","HeadPredictionMs",0,path);steady_head_enabled=read("HeadTracking","RejectPoseSpikes",1,path)!=0;submit_render_pose=read("HeadTracking","SubmitRenderPose",1,path)!=0;}
 if(read&&adjacent(self,path,sizeof(path),"Portal1VR.ini")){no_bob=read("HeadTracking","DisableHeadBob",1,path)!=0;micro_tau=read("HeadTracking","MicroJitterMs",0,path);continuous_tau=read("HeadTracking","ContinuousHeadSmoothingMs",0,path);continuous_limit=read("HeadTracking","MaxHeadLagTenthsDegree",15,path);}
 if(read&&adjacent(self,path,sizeof(path),"Portal1VR.ini"))compositor_sync=read("HeadTracking","CompositorSync",1,path)!=0;
 if(read&&adjacent(self,path,sizeof(path),"Portal1VR.ini"))disable_mouse_look=read("HeadTracking","DisableMouseLook",1,path)!=0;
 lognum("INPUT: disable mouse-look: ",disable_mouse_look);
 /* Keep one compositor render pose per frame, without nonlinear camera filters. */
 if(compositor_sync){continuous_tau=micro_tau=head_tau=head_prediction_ms=late_pose_refresh=0;rotation_gain=100;log_line("HEAD: compositor-synchronized raw tracking enabled; artificial rotation filters disabled");}
 if(micro_tau>15)micro_tau=0;if(continuous_tau>25)continuous_tau=12;if(continuous_limit<5||continuous_limit>25)continuous_limit=15;lognum("HEAD: continuous rotation smoothing ms: ",continuous_tau);lognum("HEAD: approximate rotation lag limit tenths degree: ",continuous_limit);lognum("HEAD: disable game camera bob/shake: ",no_bob);lognum("HEAD: micro jitter filter ms: ",micro_tau);
 if(units_per_meter<10||units_per_meter>80)units_per_meter=39;if(prediction_ms>30)prediction_ms=30;if(head_prediction_ms>30)head_prediction_ms=30;
 if(read&&adjacent(self,path,sizeof(path),"Portal1VR.ini")){stereo_enabled=read("Stereo","Enabled",1,path)!=0;ipd_override_mm=read("Stereo","IPDOverrideMm",0,path);if(ipd_override_mm<45||ipd_override_mm>85)ipd_override_mm=0;eye_scale=read("Stereo","EyeScalePercent",70,path);if(eye_scale<40||eye_scale>100)eye_scale=70;}
 stereo_enabled=0; /* Alpha1: Portal 1 dual-eye pass not validated. */
 if(read&&adjacent(self,path,sizeof(path),"Portal1VR.ini")){mono_scale=read("Performance","MonoCaptureScalePercent",65,path);}
 mono_scale=validated_capture_scale(mono_scale);lognum("PERF: mono capture scale percent: ",mono_scale);
 if(read&&adjacent(self,path,sizeof(path),"Portal1VR.ini")){hands_enabled=read("Controllers","Enabled",1,path)!=0;buttons_enabled=read("Controllers","TriggersEnabled",1,path)!=0;gun_pitch_offset=(int)read("Controllers","GunPitchOffset",0,path);if(gun_pitch_offset< -90||gun_pitch_offset>90)gun_pitch_offset=0;aim_enabled=read("Controllers","AimEnabled",1,path)!=0;move_enabled=read("Controllers","MovementEnabled",1,path)!=0;stick_axis_override=(int)read("Controllers","LeftStickAxis",-1,path);if(stick_axis_override<0||stick_axis_override>4)stick_axis_override=-1;stick_deadzone=read("Controllers","StickDeadzonePercent",25,path);if(stick_deadzone<15||stick_deadzone>60)stick_deadzone=25;}
 if(read&&adjacent(self,path,sizeof(path),"Portal1VR.ini")){gun_reach_percent=read("Controllers","GunReachPercent",70,path);gun_setback_cm=read("Controllers","GunSetbackCm",8,path);gun_hold=read("Controllers","HoldGunPose",1,path)!=0;}
 if(read&&adjacent(self,path,sizeof(path),"Portal1VR.ini")){right_grip_blue=read("Controllers","RightGripBlue",1,path)!=0;grab_enabled=read("Controllers","GrabEnabled",1,path)!=0;jump_enabled=read("Controllers","JumpEnabled",1,path)!=0;crouch_enabled=read("Controllers","CrouchEnabled",1,path)!=0;}
 if(read&&adjacent(self,path,sizeof(path),"Portal1VR.ini")){carry_follow=read("Controllers","CarryFollow",1,path)!=0;carry_scale=read("Controllers","CarryFollowPercent",100,path);carry_limit_cm=read("Controllers","CarryLimitCm",65,path);}
 if(carry_scale<25||carry_scale>150)carry_scale=100;if(carry_limit_cm<10||carry_limit_cm>90)carry_limit_cm=65;
 lognum("CARRY: follow enabled: ",carry_follow);
 if(read&&adjacent(self,path,sizeof(path),"Portal1VR.ini"))grab_aim_enabled=read("Controllers","GrabAimEnabled",1,path)!=0;
 lognum("USE: controller-directed pickup enabled: ",grab_aim_enabled);
 lognum("USE: right B grab enabled: ",grab_enabled);
 lognum("JUMP: left stick click enabled: ",jump_enabled);
 lognum("CROUCH: right stick click enabled: ",crouch_enabled);
 if(read&&adjacent(self,path,sizeof(path),"Portal1VR.ini")){
  snap_degrees=read("Controllers","SnapTurnDegrees",45,path);right_stick_axis=(int)read("Controllers","RightStickAxis",-1,path);snap_threshold=read("Controllers","SnapTurnThresholdPercent",55,path);
  reticle_enabled=read("Controllers","AimReticle",1,path)!=0;reticle_distance_cm=read("Controllers","ReticleDistanceCm",250,path);
 }
 if(snap_threshold<35||snap_threshold>85)snap_threshold=55;
 if(snap_degrees>45)snap_degrees=45;if(right_stick_axis<0||right_stick_axis>4)right_stick_axis=-1;
 if(reticle_distance_cm<50||reticle_distance_cm>2000)reticle_distance_cm=250;
 lognum("TURN: snap degrees: ",snap_degrees);lognum("HUD: controller reticle enabled: ",reticle_enabled);
 log_line(right_grip_blue?"HAND: right grip = primary blue; right trigger = secondary":"HAND: legacy trigger mapping enabled");
 if(gun_reach_percent<30||gun_reach_percent>100)gun_reach_percent=70;if(gun_setback_cm>30)gun_setback_cm=8;
 lognum("HAND: hold last valid visual pose: ",gun_hold);lognum("HAND: horizontal reach percent: ",gun_reach_percent);lognum("HAND: model setback cm: ",gun_setback_cm);
 lognum("STEREO: eye capture scale percent: ",eye_scale);
 lognum("STEREO: enabled: ",stereo_enabled);
 lognum("HEAD: upright portal camera enabled: ",upright_portal_view);
 lognum("HEAD: pole-safe tracking: ",pole_safe);lognum("HEAD: horizon lock: ",horizon_lock);lognum("HEAD: late main camera correction: ",late_camera);
 lognum("HEAD: position enabled: ",position_enabled);lognum("HEAD: pose prediction ms: ",prediction_ms);
 if(head_tau>60)head_tau=60;
 rotation_gain=head_gain_percent(rotation_gain);lognum("HEAD: rotation gain percent: ",rotation_gain);
 lognum("HEAD: smoothing time constant ms: ",head_tau);
 lognum("HEAD: additional HMD prediction ms: ",head_prediction_ms);lognum("HEAD: discontinuity guard enabled: ",steady_head_enabled);lognum("HEAD: late pose refresh enabled: ",late_pose_refresh);lognum("HEAD: render pose submission enabled: ",submit_render_pose);
}
static DWORD ticks_ms(void);
#include "compositor_cycle.h"
/* WaitGetPoses is called only by the Present owner, never by OverrideView.
   Do not hold the publication lock during the blocking compositor call. */
static volatile LONG sync_pose_lock;
static CompositorCycle sync_cycle;
static Pose sync_pose;
static DWORD sync_pose_stamp;
static int sync_pose_valid,sync_after_requested;
static U sync_waits,sync_wait_errors,sync_wait_total,sync_wait_peak;
static volatile LONG sync_reads,sync_fallbacks;
static void sync_count(volatile LONG *p){LONG old;do{old=InterlockedCompareExchange(p,0,0);}while(InterlockedCompareExchange(p,old+1,old)!=old);}
static U sync_implicit_matches,sync_untagged;
static int sync_wait_next(void){
 static Pose poses[64];DWORD start=ticks_ms();
 int hr=((int (WINAPI *)(void *,U,void *,U))comp[2])(poses,64,0,0);
 DWORD now=ticks_ms(),elapsed=now-start;
 ++sync_waits;sync_wait_total+=elapsed;if(elapsed>sync_wait_peak)sync_wait_peak=elapsed;
 cycle_wait_result(&sync_cycle,hr,now);
 if(hr){++sync_wait_errors;static int last=-1;if(last!=hr){last=hr;lognum("SYNC: WaitGetPoses error: ",hr);}}
 /* Reader holds the lock only for a fixed-size copy, never across a call. */
 while(InterlockedCompareExchange(&sync_pose_lock,1,0)!=0)Sleep(0);
 sync_pose_valid=!hr&&poses[0].valid&&poses[0].connected&&poses[0].result==200;
 if(sync_pose_valid){sync_pose=poses[0];sync_pose_stamp=now;}
 InterlockedExchange(&sync_pose_lock,0);
 return hr;
}
static int sync_read(Pose *out){
 DWORD now=ticks_ms();if(InterlockedCompareExchange(&sync_pose_lock,1,0)!=0)return 0;
 int ok=sync_pose_valid&&(DWORD)(now-sync_pose_stamp)<=100;
 if(ok)*out=sync_pose;
 InterlockedExchange(&sync_pose_lock,0);return ok;
}
static int sync_before_submit(void){
 if(!compositor_sync){static Pose legacy[64];return ((int (WINAPI *)(void *,U,void *,U))comp[2])(legacy,64,0,0);}
 if(cycle_needs_prime(&sync_cycle)){int hr=sync_wait_next();if(hr)return hr;}
 cycle_submit_attempt(&sync_cycle);return 0;
}
/* If the same raw pose is verified on the rendering thread, use normal
   Submit_Default, just like the retail mod. Otherwise retain the old
   explicit-pose fallback when we have a verified same-thread render pose. */
static const float (*sync_submit_matrix(const float m[3][4]))[4]{
 if(!compositor_sync)return m;
 if(m&&sync_pose_valid&&cycle_same_matrix(m,sync_pose.m)){++sync_implicit_matches;return 0;}
 if(!m)++sync_untagged;
 return m;
}
static void sync_after_present(void){
 if(!sync_after_requested)return;
 sync_after_requested=0;
 if(compositor_sync&&comp)sync_wait_next();
}
/* Never block the render thread on a camera snapshot. */
static void publish_camera_full(const float *a,const float *o,const float m[3][4],const float ref[3][4],float center,float base){
 if(InterlockedCompareExchange(&camera_lock,1,0)!=0)return;
 camera_sample.valid=a&&o;camera_sample.pose_valid=m&&ref;
 if(camera_sample.valid){for(int i=0;i<3;i++){camera_sample.angles[i]=a[i];camera_sample.origin[i]=o[i];}camera_sample.stamp=ticks_ms();}
 if(camera_sample.pose_valid){for(int i=0;i<3;i++)for(int j=0;j<4;j++){camera_sample.m[i][j]=m[i][j];camera_sample.reference[i][j]=ref[i][j];}camera_sample.center=center;camera_sample.base=base;}
 InterlockedExchange(&camera_lock,0);
}
static void publish_camera(const float *a,const float *o){publish_camera_full(a,o,0,0,0,0);}
static int read_camera(const float *o,CameraSample *sample){
 if(InterlockedCompareExchange(&camera_lock,1,0)!=0)return 0;
 int ok=camera_sample.valid&&comfort_recent(ticks_ms(),camera_sample.stamp,100)&&camera_origin_matches(o,camera_sample.origin);
 if(ok)*sample=camera_sample;
 InterlockedExchange(&camera_lock,0);return ok;
}
static void publish_rendered_pose(const float m[3][4]){
 if(InterlockedCompareExchange(&rendered_pose_lock,1,0)!=0)return;
 rendered_pose.valid=m!=0;
 if(m){for(int i=0;i<3;i++)for(int j=0;j<4;j++)rendered_pose.m[i][j]=m[i][j];rendered_pose.stamp=ticks_ms();rendered_pose.thread=current_thread();}
 InterlockedExchange(&rendered_pose_lock,0);
}
static int take_rendered_pose(float m[3][4]){
 if(InterlockedCompareExchange(&rendered_pose_lock,1,0)!=0)return 0;
 int ok=submit_render_pose&&!pose_submit_failed&&comfort_tag_ok(rendered_pose.valid,ticks_ms(),rendered_pose.stamp,rendered_pose.thread,current_thread());
 if(ok)for(int i=0;i<3;i++)for(int j=0;j<4;j++)m[i][j]=rendered_pose.m[i][j];
 rendered_pose.valid=0;InterlockedExchange(&rendered_pose_lock,0);return ok;
}
static void publish_reticle(const float *origin,const float *direction){
 if(InterlockedCompareExchange(&reticle_lock,1,0)!=0)return;
 reticle_sample.valid=origin&&direction&&reticle_enabled;
 if(reticle_sample.valid){float dist=(float)reticle_distance_cm*.01f*(float)units_per_meter;for(int i=0;i<3;i++)reticle_sample.point[i]=origin[i]+dist*direction[i];reticle_sample.stamp=ticks_ms();}
 InterlockedExchange(&reticle_lock,0);
}
static float head_elapsed_ms(int reset){
 typedef int (WINAPI *Counter)(long long *);
 static Counter counter;static long long freq,last;static DWORD last_ms;
 static int initialized,have_time;long long now;
 if(!initialized){initialized=1;HMODULE k=GetModuleHandleA("kernel32.dll");Counter f=(Counter)GetProcAddress(k,"QueryPerformanceFrequency");counter=(Counter)GetProcAddress(k,"QueryPerformanceCounter");if(!f||!f(&freq)||freq<=0)counter=0;}
 DWORD ms=ticks_ms();float dt=have_time?(float)(DWORD)(ms-last_ms):0.0f;last_ms=ms;
 if(counter&&counter(&now)){if(have_time&&last&&now>=last)dt=(float)(now-last)*1000.0f/(float)freq;last=now;}else last=0;
 have_time=1;return reset?0.0f:dt;
}
typedef void (__thiscall *ViewFn)(void *,void *);
static ViewFn original_view;static int view_installed,view_rejected,view_hits,view_motion,neutral,pose_status=-1,rec_held;static float center_yaw,center_pose[3][4];
/* OpenVR 022 legacy controller ABI: Windows x86 pack 8, 64 bytes. */
typedef struct {U packet,pad;unsigned long long pressed,touched;float axes[5][2];} ControllerState;
typedef char controller_size_check[sizeof(ControllerState)==64?1:-1];
static void *controller_engine;static int controller_engine_bad;
static int trigger_down[2],trigger_armed[2];
#include "fire_buttons.h"
static int controller_game(void){
 if(!owner_thread||current_thread()!=owner_thread){static int warned;if(!warned){warned=1;log_line("HAND: not on game window thread; controller hook inactive on this call");}return 0;}
 if(!controller_engine&&!controller_engine_bad){
  unsigned char *b=(unsigned char *)GetModuleHandleA("engine.dll");if(!b)return 0;
  typedef void *(__cdecl *Create)(const char *,int *);Create f=(Create)GetProcAddress(b,"CreateInterface");
  if(!p1_image(b,0x675781e6,0x6d9000)){controller_engine_bad=1;log_line("P1: engine build mismatch; commands disabled");return 0;}
  void *o=f?f("VEngineClient014",0):0;
  if(!o||*(void ***)o!=(void **)(b+0x3231c0))o=f?f("VEngineClient013",0):0;
  if(!o||*(void ***)o!=(void **)(b+0x3231c0)){controller_engine_bad=1;log_line("HAND: engine interface validation failed; triggers disabled");return 0;}
  void **v=*(void ***)o;if(v[7]!=b+0xc6b40||v[26]!=b+0x1b4b70){controller_engine_bad=1;log_line("HAND: engine command slot validation failed");return 0;}
  controller_engine=o;log_line("HAND: engine command interface verified");
 }
 if(!controller_engine)return 0;
 return V(controller_engine,26,unsigned char (__thiscall *)(void *))(controller_engine)!=0;
}
static U hand_index(int role){return ((U (WINAPI *)(int))sys[17])(role);}
static int hand_pose_valid(const Pose *p){
 if(!p->valid||!p->connected||p->result!=200)return 0;
 for(int i=0;i<3;i++)for(int j=0;j<4;j++)if(!finitef(p->m[i][j])||absf(p->m[i][j])>(j==3?100.0f:1.01f))return 0;
 return 1;
}
/* Left stick: legacy joystick axis, with neutral arming and hysteresis. */
static int move_down[4],move_armed,move_axis=-1;static U move_device=0xffffffffu;
static void controller_move(int active){
 static const char *on[]={"+forward 911","+back 912","+moveleft 913","+moveright 914"};
 static const char *off[]={"-forward 911","-back 912","-moveleft 913","-moveright 914"};
 ControllerState c={0};U idx=active&&move_enabled?hand_index(1):0xffffffffu;
 int valid=idx<64&&((unsigned char (WINAPI *)(U,ControllerState *,U))sys[33])(idx,&c,sizeof(c));
 if(valid&&(idx!=move_device||move_axis<0)){
  move_device=idx;move_axis=stick_axis_override;
  if(move_axis<0)for(int i=0;i<5;i++){int err=0;int t=((int (WINAPI *)(U,int,int *))sys[23])(idx,3002+i,&err);if(!err&&t==2){move_axis=i;break;}}
  if(move_axis<0)move_axis=0; /* Touch legacy mappings usually use axis0. */
  lognum("MOVE: left stick axis: ",move_axis);move_armed=0;
 }
 float x=valid?c.axes[move_axis][0]:0,y=valid?c.axes[move_axis][1]:0;
 if(!finitef(x)||!finitef(y)||absf(x)>1.05f||absf(y)>1.05f)valid=0;
 float dz=(float)stick_deadzone*.01f;
 if(!valid){move_armed=0;move_device=0xffffffffu;}
 else if(absf(x)<dz*.65f&&absf(y)<dz*.65f)move_armed=1;
 if(valid&&snap_offset!=0.0f)snap_move_basis(snap_offset,&x,&y);
 float values[4]={y,-y,-x,x};
 for(int i=0;i<4;i++){
  int want=valid&&move_armed&&values[i]>(move_down[i]?dz*.65f:dz);
  if(want!=move_down[i]){const char *cmd=want?on[i]:off[i];V(controller_engine,7,void (__thiscall *)(void *,const char *))(controller_engine,cmd);move_down[i]=want;log_line(cmd);}
 }
}
/* Portal 1 FirePortal(bool, Vector*, bool) returns float and accepts a world-space direction override.
   Only redirect the two verified player attack call sites, and only for the
   local single-player portal gun while a Touch trigger is active. */
typedef float (__thiscall *FirePortalFn)(void *,int,const float *,int);
static unsigned char *server_base;static FirePortalFn original_fire;
static int aim_installed,aim_rejected;static float gun_direction[3],gun_basis[3][3],body_yaw;static DWORD body_stamp;static int body_valid;static DWORD aim_stamp;static int aim_valid;
static float __fastcall hooked_fire(void *weapon,void *unused,int portal2,const float *dir,int flag){
 (void)unused;const float *use=dir;float d[3];
 if(!dir&&!flag&&aim_enabled&&hands_enabled&&aim_valid&&owner_thread&&current_thread()==owner_thread&&
    (DWORD)(ticks_ms()-aim_stamp)<250&&portal2>=0&&portal2<=1&&trigger_down[portal2]&&weapon&&
    *(void ***)weapon==(void **)(server_base+0x614d7c)){
  /* gpGlobals is the pointer used for curtime at +0xc in this build.
     Source maxClients is +0x14. Only listen-server single-player. */
  unsigned char *globals=*(unsigned char **)(server_base+0x700808);
  U owner=*(U *)((unsigned char *)weapon+0x460);
  if(globals&&*(int *)(globals+0x14)==1&&owner!=0xffffffffu&&(owner&0xfffu)==1){
   for(int i=0;i<3;i++)d[i]=gun_direction[i];use=d;
   logfloat("AIM: controller shot X: ",d[0]);logfloat("AIM: controller shot Y: ",d[1]);logfloat("AIM: controller shot Z: ",d[2]);
  }
 }
 return original_fire(weapon,portal2,use,flag);
}
static int patch_call(unsigned char *site,void *target){
 typedef int (WINAPI *Protect)(void *,U,U,U *);typedef int (WINAPI *Flush)(void *,const void *,U);
 HMODULE k=GetModuleHandleA("kernel32.dll");Protect protect=(Protect)GetProcAddress(k,"VirtualProtect");Flush flush=(Flush)GetProcAddress(k,"FlushInstructionCache");U old,tmp;
 if(!protect||!flush||!protect(site,5,0x40,&old))return 0;
 U rel=(U)target-(U)(site+5);for(int i=0;i<4;i++)site[1+i]=(unsigned char)(rel>>(8*i));
 flush((void *)-1,site,5);protect(site,5,old,&tmp);return 1;
}
static void install_aim(void){
 if(aim_installed||aim_rejected||!aim_enabled||!owner_thread||current_thread()!=owner_thread)return;
 unsigned char *b=(unsigned char *)GetModuleHandleA("server.dll");if(!b)return;
 if(!p1_image(b,0x67578384,0x83e000)){aim_rejected=1;log_line("P1 AIM: server build mismatch; stock aim retained");return;}
 unsigned char *f=b+0x46a860,*a=b+0x46a70e,*c=b+0x46a7be;void **vt=(void **)(b+0x614d7c);
 if(f[0]!=0x55||f[1]!=0x8b||f[2]!=0xec||f[3]!=0x81||f[4]!=0xec||f[5]!=0x98||f[6]!=1||f[0x649]!=0xc2||f[0x64a]!=0x0c||f[0x64b]!=0||
    vt[272]!=b+0x46c940||vt[273]!=b+0x46cb20||a[0]!=0xe8||c[0]!=0xe8||
    a[-8]!=0x6a||a[-7]!=0||a[-6]!=0x6a||a[-5]!=0||a[-4]!=0x6a||a[-3]!=0||
    c[-8]!=0x6a||c[-7]!=0||c[-6]!=0x6a||c[-5]!=0||c[-4]!=0x6a||c[-3]!=1||
    (U)(a+5)+*(U *)(a+1)!=(U)f||(U)(c+5)+*(U *)(c+1)!=(U)f){aim_rejected=1;log_line("P1 AIM: signatures mismatch; stock aim retained");return;}
 server_base=b;original_fire=(FirePortalFn)f;
 int left=patch_call(a,hooked_fire),right=left&&patch_call(c,hooked_fire);
 if(left&&right){aim_installed=1;log_line("P1 AIM: verified Portal 1 direction override hooks installed");}
 else{if(left)patch_call(a,f);if(right)patch_call(c,f);aim_rejected=1;log_line("P1 AIM: patch failed; stock aim retained");}
}
/* Portal 1 native CGrabController::UpdateObject port. Only the player pickup
   controller callsites are redirected; the weapon carry callsite is untouched.
   No changes to entity origins, player view angles, or physics ownership. */
#include "carry_follow.h"
static unsigned char *carry_server;
static int carry_installed,carry_rejected,carry_ready;
static U carry_generation,carry_old_generation,carry_handle,carry_device;
static DWORD carry_stamp;
static float carry_start[3],carry_offset[3],carry_angles[3];
static void *carry_scope_player;
typedef unsigned char (__thiscall *CarryUpdateFn)(void *,void *,float);
typedef const float *(__thiscall *CarryAnglesFn)(void *);
typedef float *(__thiscall *CarryOriginFn)(void *,float *);
static CarryUpdateFn original_carry_update;
static CarryAnglesFn original_carry_angles;
static CarryOriginFn original_carry_origin;
static const float *__fastcall hooked_carry_angles(void *player,void *unused){
 (void)unused;
 if(carry_scope_player==player&&current_thread()==owner_thread)return carry_angles;
 return original_carry_angles(player);
}
static float *__fastcall hooked_carry_origin(void *player,void *unused,float *out){
 (void)unused;float *r=original_carry_origin(player,out);
 if(r&&r==out&&carry_scope_player==player&&current_thread()==owner_thread)for(int i=0;i<3;i++)r[i]+=carry_offset[i];
 return r;
}
static unsigned char __fastcall hooked_carry_update(void *grab,void *unused,void *player,float error){
 (void)unused;
 if(!carry_follow||!carry_installed||!grab||!player||!sys||!hands_enabled||!neutral||!owner_thread||current_thread()!=owner_thread||carry_scope_player)
  return original_carry_update(grab,player,error);
 /* Check exact local listen-server player and live held entity handle. */
 unsigned char *globals=*(unsigned char **)(carry_server+0x700808);
 unsigned char *list=*(unsigned char **)(carry_server+0x66c9fc);
 if(!globals||*(int *)(globals+0x14)!=1||!list||*(void **)(list+0x14)!=player||*(void ***)player!=(void **)(carry_server+0x60ce5c))return original_carry_update(grab,player,error);
 /* The embedded grab controller begins at pickup +0x338. Verify its
    vtable, its containing pickup class and its owning player (+0x2090). */
 unsigned char *pickup=(unsigned char *)grab-0x338;
 if(*(void ***)grab!=(void **)(carry_server+0x612f80)||*(void ***)pickup!=(void **)(carry_server+0x613144)||*(void **)((unsigned char *)grab+0x2090)!=player)return original_carry_update(grab,player,error);
 U handle=*(U *)((unsigned char *)grab+0x2050);
 DWORD now=ticks_ms();
 static int entered;if(!entered){entered=1;log_line("P1 CARRY: local pickup controller verified at runtime");}
 if(handle==0xffffffffu||!body_valid||(DWORD)(now-body_stamp)>250||!((unsigned char (WINAPI *)(void))sys[38])()||!controller_game()||*((unsigned char *)player+0x12c1)){
  carry_ready=0;return original_carry_update(grab,player,error);
 }
 U idx=hand_index(2);static Pose poses[64];
 if(idx>=64){carry_ready=0;return original_carry_update(grab,player,error);}
 poses[idx].valid=poses[idx].connected=0;
 ((void (WINAPI *)(int,float,Pose *,U))sys[11])(1,(float)prediction_ms*.001f,poses,idx+1);
 Pose *p=&poses[idx];
 if(!hand_pose_valid(p)){carry_ready=0;return original_carry_update(grab,player,error);}
 float pos[3]={p->m[0][3],p->m[1][3],p->m[2][3]};
 float x=p->m[0][2],z=p->m[2][2],h=root(x*x+z*z);
 if(carry_new_session(carry_ready,carry_handle,handle,carry_device,idx,carry_old_generation,carry_generation,(DWORD)(now-carry_stamp))){
  for(int i=0;i<3;i++)carry_start[i]=pos[i];
  carry_ready=1;carry_handle=handle;carry_device=idx;carry_old_generation=carry_generation;
  log_line("CARRY: right-hand carry reference initialized");
 }
 carry_stamp=now;
 float yaw=wrap(body_yaw-center_yaw);
 carry_delta(carry_start,pos,cosine(yaw),sine(yaw),(float)units_per_meter*(float)carry_scale*.01f,(float)carry_limit_cm*.01f,carry_offset);
 carry_angles[0]=angle(p->m[1][2],h)+(float)gun_pitch_offset;
 if(carry_angles[0]>85)carry_angles[0]=85;if(carry_angles[0]<-85)carry_angles[0]=-85;
 if(h>=.001f)carry_angles[1]=wrap(body_yaw+angle(x,z)-center_yaw);else carry_angles[1]=body_yaw;
 carry_angles[2]=0; /* Native carry routine controls object rotation. */
 carry_scope_player=player;
 unsigned char result=original_carry_update(grab,player,error);
 carry_scope_player=0;
 if(!result)carry_ready=0;
 static U updates;if(++updates==1)log_line("CARRY: native pickup update using right controller");
 if(updates%120==0){lognum("CARRY: tracked updates: ",updates);logfloat("CARRY: offset X: ",carry_offset[0]);logfloat("CARRY: offset Y: ",carry_offset[1]);logfloat("CARRY: offset Z: ",carry_offset[2]);}
 return result;
}
static void install_carry(void){
 if(carry_installed||carry_rejected||!carry_follow||!owner_thread||current_thread()!=owner_thread)return;
 unsigned char *b=(unsigned char *)GetModuleHandleA("server.dll");if(!b)return;
 if(!p1_image(b,0x67578384,0x83e000)){carry_rejected=1;log_line("P1 CARRY: server build mismatch; stock pickup retained");return;}
 void **vt=(void **)(b+0x60ce5c),**pick=(void **)(b+0x613144);
 unsigned char *f=b+0x468300,*a=b+0x4682c7,*c=b+0x46932e;
 if(vt[0]!=b+0x43f870||vt[131]!=b+0x122ac0||vt[267]!=b+0x4dce0||pick[0]!=b+0x45e2a0||pick[97]!=b+0x4690e0||
 f[0]!=0x53||f[1]!=0x8b||f[2]!=0xdc||f[3]!=0x83||f[4]!=0xec||f[5]!=8||f[0x514]!=0xc2||f[0x515]!=8||f[0x516]!=0||f[0xc35]!=0xc2||f[0xc36]!=8||
 a[0]!=0xe8||c[0]!=0xe8||a[-3]!=0x52||a[-2]!=0x8b||a[-1]!=0xce||c[-7]!=0x50||c[-6]!=0x8d||c[-5]!=0x8e||
 (U)(a+5)+*(U *)(a+1)!=(U)f||(U)(c+5)+*(U *)(c+1)!=(U)f){carry_rejected=1;log_line("P1 CARRY: signature mismatch; stock pickup retained");return;}
 carry_server=b;original_carry_update=(CarryUpdateFn)f;original_carry_angles=(CarryAnglesFn)vt[131];original_carry_origin=(CarryOriginFn)vt[267];
 int pa=patch(&vt[131],hooked_carry_angles),po=pa&&patch(&vt[267],hooked_carry_origin);
 int ca=po&&patch_call(a,hooked_carry_update),cc=ca&&patch_call(c,hooked_carry_update);
 if(cc){carry_installed=1;log_line("P1 CARRY: verified native pickup hooks installed");return;}
 if(ca)patch_call(a,f);if(po)patch(&vt[267],original_carry_origin);if(pa)patch(&vt[131],original_carry_angles);
 carry_rejected=1;log_line("P1 CARRY: hook installation failed; stock pickup retained");
}
/* Only these two native use-ray calls are redirected; no global eye-angle
   change, no extra pickup attempts and no bypass of native range/LOS checks. */
#include "grab_button.h"
#include "grab_aim.h"
static GrabButton grab_state={0,0,0xffffffffu};
static int grab_aim_installed,grab_aim_rejected,grab_press_valid;
static DWORD grab_press_stamp;
static unsigned char *grab_aim_server;
static float grab_press_basis[3][3];
typedef void (__thiscall *UseVectorsFn)(void *,float *,float *,float *);
static UseVectorsFn original_use_vectors;
static void __fastcall hooked_use_vectors(void *player,void *unused,float *forward,float *right,float *up){
 (void)unused;
 if(!grab_aim_installed||!grab_aim_enabled||!grab_enabled||!hands_enabled||!sys||!neutral||!player||!owner_thread||current_thread()!=owner_thread||!aim_valid||!body_valid){original_use_vectors(player,forward,right,up);return;}
 unsigned char *globals=*(unsigned char **)(grab_aim_server+0x700808);
 unsigned char *list=*(unsigned char **)(grab_aim_server+0x66c9fc);
 if(!globals||*(int *)(globals+0x14)!=1||!list||*(void **)(list+0x14)!=player||*(void ***)player!=(void **)(grab_aim_server+0x60ce5c)||!((unsigned char (WINAPI *)(void))sys[38])()){original_use_vectors(player,forward,right,up);return;}
 DWORD now=ticks_ms();int edge=(*(U *)((unsigned char *)player+0xa84)&0x20)!=0;
 int selected=grab_aim_select(grab_state.down,edge,grab_press_valid,(U)(now-grab_press_stamp),(U)(now-aim_stamp));
 if(!selected||(DWORD)(now-body_stamp)>=250){original_use_vectors(player,forward,right,up);return;}
 grab_aim_vectors(selected==2?grab_press_basis:gun_basis,forward,right,up);
 static U calls;if(++calls==1||edge){log_line("P1 USE: pickup ray follows right-controller HUD");logfloat("P1 USE: aim X: ",(selected==2?grab_press_basis:gun_basis)[0][0]);logfloat("P1 USE: aim Y: ",(selected==2?grab_press_basis:gun_basis)[1][0]);logfloat("P1 USE: aim Z: ",(selected==2?grab_press_basis:gun_basis)[2][0]);}
}
static void install_grab_aim(void){
 if(grab_aim_installed||grab_aim_rejected||!grab_aim_enabled||!grab_enabled||!owner_thread||current_thread()!=owner_thread)return;
 unsigned char *b=(unsigned char *)GetModuleHandleA("server.dll");if(!b)return;
 if(!p1_image(b,0x67578384,0x83e000)){grab_aim_rejected=1;log_line("P1 USE: server build mismatch; stock pickup aim retained");return;}
 void **vt=(void **)(b+0x60ce5c);unsigned char *f=b+0x122c60,*a=b+0x444020,*c=b+0x4417bc;
 if(vt[0]!=b+0x43f870||vt[407]!=b+0x441690||vt[409]!=b+0x443ff0||
 f[0]!=0x55||f[1]!=0x8b||f[2]!=0xec||f[0x33]!=0xc2||f[0x34]!=0x0c||f[0x35]!=0||f[0x52]!=0xc2||f[0x53]!=0x0c||f[0x54]!=0||
 a[0]!=0xe8||c[0]!=0xe8||a[-1]!=0x50||c[-1]!=0x50||a[5]!=0x8b||a[6]!=0x07||c[5]!=0x8b||c[6]!=0x06||
 (U)(a+5)+*(U *)(a+1)!=(U)f||(U)(c+5)+*(U *)(c+1)!=(U)f){grab_aim_rejected=1;log_line("P1 USE: signature mismatch; stock pickup aim retained");return;}
 grab_aim_server=b;original_use_vectors=(UseVectorsFn)f;
 int first=patch_call(a,hooked_use_vectors),second=first&&patch_call(c,hooked_use_vectors);
 if(second){grab_aim_installed=1;log_line("P1 USE: verified controller pickup ray hooks installed");return;}
 if(first)patch_call(a,f);grab_aim_rejected=1;log_line("P1 USE: hook failed; stock pickup aim retained");
}
static void controller_snap(int active){
 static int armed,types[5],reported=-1;static unsigned mask;static U device=0xffffffffu;
 static DWORD diag_stamp;static float peaks[5];
 if(!snap_degrees||!active){armed=0;device=0xffffffffu;return;}
 U idx=hand_index(2);ControllerState c={0};
 int valid=idx<64&&((unsigned char (WINAPI *)(U,ControllerState *,U))sys[33])(idx,&c,sizeof(c));
 if(!valid){if(reported!=0){reported=0;log_line("TURN: right controller state unavailable");}armed=0;device=0xffffffffu;return;}
 if(reported!=1){reported=1;log_line("TURN: right controller state available");}
 if(idx!=device){device=idx;armed=0;
  lognum("TURN: right device index: ",idx);
  for(int i=0;i<5;i++){int err=0;int t=((int (WINAPI *)(U,int,int *))sys[23])(idx,3002+i,&err);types[i]=err?-1:t;peaks[i]=0;lognum("TURN: axis index: ",i);lognum("TURN: axis type: ",types[i]);}
  mask=snap_axis_mask(types,right_stick_axis);lognum("TURN: eligible axes mask: ",mask);diag_stamp=ticks_ms();
 }
 for(int i=0;i<5;i++)if(finitef(c.axes[i][0])&&absf(c.axes[i][0])<=1.05f&&absf(c.axes[i][0])>peaks[i])peaks[i]=absf(c.axes[i][0]);
 if((DWORD)(ticks_ms()-diag_stamp)>=2500){
  int seen=0;for(int i=0;i<5;i++)if(peaks[i]>.1f)seen=1;
  if(seen){for(int i=0;i<5;i++){lognum("TURN: peak X axis index: ",i);logfloat("TURN: peak absolute X bits: ",peaks[i]);}}
  for(int i=0;i<5;i++)peaks[i]=0;diag_stamp=ticks_ms();
 }
 int chosen,step=snap_axes_step(valid,c.axes,mask,(float)snap_threshold*.01f,&armed,&chosen);if(!step)return;
 snap_offset=snap_heading(snap_offset,(float)step*(float)snap_degrees);
 aim_valid=0;body_valid=0;grab_press_valid=0;publish_reticle(0,0);publish_camera(0,0);
 log_line(step>0?"TURN: VR heading snapped left":"TURN: VR heading snapped right");
 lognum("TURN: active right stick axis: ",chosen);logfloat("TURN: persistent yaw offset bits: ",snap_offset);
}
static void controller_grab(int active){
 ControllerState c={0};U idx=active&&grab_enabled?hand_index(2):0xffffffffu;
 int valid=idx<64&&((unsigned char (WINAPI *)(U,ControllerState *,U))sys[33])(idx,&c,sizeof(c));
 if(!valid||idx!=grab_state.device)grab_press_valid=0;
 int change=grab_step(&grab_state,valid,idx,c.pressed);
 if(change){if(change>0){++carry_generation;carry_ready=0;grab_press_stamp=ticks_ms();grab_press_valid=aim_valid&&body_valid&&(DWORD)(grab_press_stamp-aim_stamp)<250;
  if(grab_press_valid)for(int i=0;i<3;i++)for(int j=0;j<3;j++)grab_press_basis[i][j]=gun_basis[i][j];}const char *cmd=change>0?"+use 921":"-use 921";
  V(controller_engine,7,void (__thiscall *)(void *,const char *))(controller_engine,cmd);
  log_line(change>0?"USE: right B pressed (+use 921)":"USE: right B released (-use 921)");}
}
/* Click the left joystick (L3), not its deflection or touch sensor.
   Match the locomotion axis selection even if locomotion is disabled. */
#include "jump_button.h"
static GrabButton jump_state={0,0,0xffffffffu};
static U jump_device=0xffffffffu;static int jump_axis=-1;
static void controller_jump(int active){
 ControllerState c={0};U idx=active&&jump_enabled?hand_index(1):0xffffffffu;
 int valid=idx<64&&((unsigned char (WINAPI *)(U,ControllerState *,U))sys[33])(idx,&c,sizeof(c));
 if(valid&&(idx!=jump_device||jump_axis<0)){
  int types[5];for(int i=0;i<5;i++){int err=0;int t=((int (WINAPI *)(U,int,int *))sys[23])(idx,3002+i,&err);types[i]=err?-1:t;}
  jump_axis=jump_axis_select(types,stick_axis_override);jump_device=idx;
  lognum("JUMP: left stick click axis: ",jump_axis);
 }
 if(!valid){jump_device=0xffffffffu;jump_axis=-1;}
 int change=jump_step(&jump_state,valid,idx,c.pressed,jump_axis);
 if(change){const char *cmd=change>0?"+jump 922":"-jump 922";
  V(controller_engine,7,void (__thiscall *)(void *,const char *))(controller_engine,cmd);
  log_line(change>0?"JUMP: left stick clicked (+jump 922)":"JUMP: left stick released (-jump 922)");}
}
/* Right joystick click (R3): hold to crouch, release to stand. */
static GrabButton crouch_state={0,0,0xffffffffu};
static U crouch_device=0xffffffffu;static int crouch_axis=-1;
static void controller_crouch(int active){
 ControllerState c={0};U idx=active&&crouch_enabled?hand_index(2):0xffffffffu;
 int valid=idx<64&&((unsigned char (WINAPI *)(U,ControllerState *,U))sys[33])(idx,&c,sizeof(c));
 if(valid&&(idx!=crouch_device||crouch_axis<0)){
  int types[5];for(int i=0;i<5;i++){int err=0;int t=((int (WINAPI *)(U,int,int *))sys[23])(idx,3002+i,&err);types[i]=err?-1:t;}
  crouch_axis=jump_axis_select(types,right_stick_axis);crouch_device=idx;
  lognum("CROUCH: right stick click axis: ",crouch_axis);
 }
 if(!valid){crouch_device=0xffffffffu;crouch_axis=-1;}
 int change=jump_step(&crouch_state,valid,idx,c.pressed,crouch_axis);
 if(change){const char *cmd=change>0?"+duck 923":"-duck 923";
  V(controller_engine,7,void (__thiscall *)(void *,const char *))(controller_engine,cmd);
  log_line(change>0?"CROUCH: right stick clicked (+duck 923)":"CROUCH: right stick released (-duck 923)");}
}
/* Native CViewEffects::ApplyShake adds an XYZ offset and roll, nothing else.
   Keep the effects simulation intact; skip only application of camera shake. */
typedef void (__thiscall *ShakeFn)(void *,float *,float *,float);
static ShakeFn original_shake;
static int shake_installed,shake_rejected;
static void __fastcall hooked_shake(void *o,void *unused,float *pos,float *ang,float scale){
 (void)unused;
 if(no_bob&&sys&&neutral){static int logged;if(!logged){logged=1;log_line("HEAD: native game camera shake suppressed");}return;}
 original_shake(o,pos,ang,scale);
}
static void install_no_bob(void){
 if(!no_bob||shake_installed||shake_rejected||!owner_thread||current_thread()!=owner_thread)return;
 unsigned char *b=(unsigned char *)GetModuleHandleA("client.dll");if(!b)return;
 if(!p1_client(b)){shake_rejected=1;return;}
 void **v=(void **)(b+0x3daf54);unsigned char *f=b+0x1d1fe0;
 if(v[7]!=b+0x1d2050||v[8]!=f||v[9]!=b+0x1d2ae0||f[0]!=0x55||f[1]!=0x8b||f[2]!=0xec||f[0x59]!=0xc2||f[0x5a]!=0x0c||f[0x5b]!=0){shake_rejected=1;log_line("P1 HEAD: shake signature mismatch");return;}
 original_shake=(ShakeFn)f;if(patch(&v[8],hooked_shake)){shake_installed=1;log_line("P1 HEAD: verified native camera shake hook installed");}else shake_rejected=1;
}
static void controller_buttons(int tracking_ok){
 if(!owner_thread||current_thread()!=owner_thread)return;
 int in_game=controller_game();if(!controller_engine)return;
 static int bob_applied,mouse_look_applied;
 if(!in_game){clear_gun_pose();bob_applied=0;mouse_look_applied=0;}
 /* Use the native mouse-axis scale cvars, not a Windows input hook.
    Menu pointer, mouse buttons, controller and compositor pose are unaffected. */
 if(in_game&&disable_mouse_look&&!mouse_look_applied){
  V(controller_engine,7,void (__thiscall *)(void *,const char *))(controller_engine,"m_yaw 0");
  V(controller_engine,7,void (__thiscall *)(void *,const char *))(controller_engine,"m_pitch 0");
  mouse_look_applied=1;log_line("INPUT: requested m_yaw 0 and m_pitch 0 (mouse-look disabled)");
 }
 if(in_game&&tracking_ok&&no_bob&&!bob_applied){V(controller_engine,7,void (__thiscall *)(void *,const char *))(controller_engine,"cl_bob 0");bob_applied=1;log_line("HEAD: requested cl_bob 0");}
 install_no_bob();
 int input_active=tracking_ok&&in_game&&hands_enabled&&sys&&((unsigned char (WINAPI *)(void))sys[38])();
 controller_snap(input_active);controller_move(input_active);controller_grab(input_active);controller_jump(input_active);controller_crouch(input_active);int active=input_active&&buttons_enabled;
 if(!input_active){aim_valid=0;publish_reticle(0,0);}
 for(int i=0;i<2;i++){
  ControllerState c={0};U idx=active?hand_index(fire_role(right_grip_blue,i)):0xffffffffu;
  int valid=idx<64&&((unsigned char (WINAPI *)(U,ControllerState *,U))sys[33])(idx,&c,sizeof(c));
  int pressed=valid&&fire_pressed(right_grip_blue,i,c.pressed);
  int want=fire_gate(valid,pressed,&trigger_armed[i]);
  if(want!=trigger_down[i]){
   const char *cmd=i?(want?"+attack2 902":"-attack2 902"):(want?"+attack 901":"-attack 901");
   V(controller_engine,7,void (__thiscall *)(void *,const char *))(controller_engine,cmd);
   trigger_down[i]=want;log_line(cmd);
  }
 }
}
typedef void (__thiscall *GunViewFn)(void *,const float *,const float *);
static GunViewFn original_gunview;static int gun_installed,gun_rejected,gun_logged,gun_pose_status=-1;static U gun_calls;
static void __fastcall hooked_gunview(void *o,void *unused,const float *pos,const float *ang){
 (void)unused;configure_head();aim_valid=0;publish_reticle(0,0);
 if(!gun_calls++)log_line("HAND: player CalcViewModelView called");
 if(!sys||!hands_enabled||!neutral||!pos||!ang){original_gunview(o,pos,ang);return;}
 if(!controller_game()){if(owner_thread&&current_thread()==owner_thread)clear_gun_pose();original_gunview(o,pos,ang);return;}
 for(int i=0;i<3;i++)if(!finitef(pos[i])||absf(pos[i])>1000000||!finitef(ang[i])||absf(ang[i])>360){original_gunview(o,pos,ang);return;}
 U idx=hand_index(2);static Pose all[64];int ok=0;
 if(idx<64){
  all[idx].valid=all[idx].connected=0;
  ((void (WINAPI *)(int,float,Pose *,U))sys[11])(1,(float)prediction_ms*0.001f,all,idx+1);
  ok=hand_pose_valid(&all[idx]);
 }
 if(idx<64&&gun_pose.ready&&idx!=gun_pose.device)gun_pole.ready=0;
 int selected=gun_pose_select(&gun_pose,idx,ok,ok?all[idx].m:0,gun_hold);
 if(selected!=gun_pose_status){gun_pose_status=selected;log_line(selected==2?"HAND: live right controller pose":selected==1?"HAND: tracking interrupted; holding last valid visual gun pose":"HAND: no usable right controller pose");}
 if(!selected){gun_pole.ready=0;original_gunview(o,pos,ang);return;}
 float reference_yaw=body_valid&&(DWORD)(ticks_ms()-body_stamp)<250?body_yaw:snap_heading(ang[1],snap_offset);
 float yaw=wrap(reference_yaw-center_yaw),off[3],newpos[3];
 pose_translation(center_pose,gun_pose.m,cosine(yaw),sine(yaw),(float)units_per_meter,1.5f,off);
 /* Track Euler continuity in raw tracking space, independent of F8 or snap yaw. */
 float hand_angles[3];pole_head_angles(&gun_pole,gun_pose.m,0,0,0,hand_angles);
 float newang[3]={wrap(hand_angles[0]+(float)gun_pitch_offset),wrap(reference_yaw+hand_angles[1]-center_yaw),hand_angles[2]};
 float b[3][3],direction[3];camera_basis(newang[0],newang[1],newang[2],b);
 for(int i=0;i<3;i++)direction[i]=b[i][0];
 /* A cached pose is visual only. Do not publish stale server aim or HUD. */
 if(selected==2){for(int i=0;i<3;i++){gun_direction[i]=direction[i];for(int j=0;j<3;j++)gun_basis[i][j]=b[i][j];}aim_stamp=ticks_ms();aim_valid=1;}
 /* Visual-only: compress horizontal reach, preserve vertical reach, then move
    the model back along its forward axis. Do not change gameplay aim. */
 gun_visual_position(pos,off,direction,(float)gun_reach_percent*.01f,(float)gun_setback_cm*.01f*(float)units_per_meter,newpos);
 original_gunview(o,newpos,newang);
 if(selected==2)publish_reticle(pos,gun_direction);
 if(!gun_logged){gun_logged=1;log_line("HAND: compact controller reach applied to visible viewmodel (visual only)");}
 if(gun_calls%300==0){logfloat("HAND: gun yaw bits: ",newang[1]);logfloat("HAND: gun pitch bits: ",newang[0]);logfloat("HAND: gun X offset bits: ",off[0]);logfloat("HAND: gun Y offset bits: ",off[1]);logfloat("HAND: gun Z offset bits: ",off[2]);}
}
static void install_gunview(void){
 if(gun_installed||gun_rejected||!view_installed)return;unsigned char *b=(unsigned char *)GetModuleHandleA("client.dll");if(!b)return;
 if(!p1_client(b)){gun_rejected=1;return;}
 void **v=(void **)(b+0x3f7f3c);unsigned char *f=b+0x228ed0;
 if(v[0]!=b+0x228520||v[223]!=b+0x228b20||v[224]!=f||v[225]!=b+0x1351c0||f[0]!=0x55||f[1]!=0x8b||f[2]!=0xec||f[3]!=0x83||f[4]!=0xec||f[5]!=0x30||f[0x14d]!=0xc2||f[0x14e]!=8||f[0x14f]!=0){gun_rejected=1;log_line("P1 HAND: viewmodel table validation failed");return;}
 original_gunview=(GunViewFn)f;if(patch(&v[224],hooked_gunview)){gun_installed=1;log_line("P1 HAND: CalcViewModelView hook installed (slot 224)");}else gun_rejected=1;
}
static int recenter_key(void){typedef short (WINAPI *Key)(int);HMODULE u=GetModuleHandleA("user32.dll");Key f=u?(Key)GetProcAddress(u,"GetAsyncKeyState"):0;return f&&(f(0x77)&0x8000);}
static void __fastcall hooked_view(void *o,void *unused,void *setup){
 (void)unused;original_view(o,setup);if(!setup||!sys)return;
 if(((unsigned char *)setup)[0x24]||*(int *)((unsigned char *)setup+0x1c)!=0)return;
 if(!view_hits++)log_line("HEAD: client OverrideView called");
 if(owner_thread&&current_thread()!=owner_thread&&view_hits==1)log_line("HEAD: OverrideView on non-window thread; editing only its local camera setup");
 configure_head();install_aim();install_carry();install_grab_aim();
 Pose p={0};typedef void (WINAPI *GetPose)(int,float,Pose *,U);
 if(compositor_sync&&sync_read(&p)){sync_count(&sync_reads);static int logged;if(!logged){logged=1;log_line("SYNC: camera using compositor render pose from previous Present");}}
 else{if(compositor_sync)sync_count(&sync_fallbacks);((GetPose)sys[11])(1,(float)head_prediction_ms*0.001f,&p,1);}
 int status=(p.valid?1:0)|(p.connected?2:0)|(p.result<<2);
 if(status!=pose_status){pose_status=status;lognum("HEAD: pose valid: ",p.valid);lognum("HEAD: pose connected: ",p.connected);lognum("HEAD: tracking result: ",p.result);}
 int live=p.valid&&p.connected&&p.result==200&&comfort_matrix_valid(p.m);
 controller_buttons(live);
 int key=recenter_key();
 if(live&&steady_head_enabled&&!steady_accept(&steady_head,p.m,ticks_ms(),!neutral||(key&&!rec_held))){
  ++rejected_head_samples;static int spike_logged;if(!spike_logged){spike_logged=1;log_line("HEAD: rejected isolated discontinuous HMD sample; holding previous pose");}live=0;
 }
 static Pose last_good;static DWORD last_good_ms;static int have_good,loss_logged;
 if(live){last_good=p;last_good_ms=ticks_ms();have_good=1;if(loss_logged){loss_logged=0;log_line("HEAD: tracking recovered; retaining original recenter reference");}}
 else{
  if(!loss_logged){loss_logged=1;log_line("HEAD: tracking interrupted; retaining recenter reference");}
  aim_valid=0;
  if(neutral&&have_good&&comfort_recent(ticks_ms(),last_good_ms,100))p=last_good;
  else{body_valid=0;continuous_head.ready=0;micro_jitter.ready=0;publish_camera(0,0);return;}
 }
 float x=p.m[0][2],z=p.m[2][2];
 float *a=(float *)((unsigned char *)setup+0x4c),*origin=(float *)((unsigned char *)setup+0x40);
 for(int i=0;i<3;i++)if(!finitef(a[i])||absf(a[i])>360||!finitef(origin[i])||absf(origin[i])>1000000)return;
 int reset=live&&(!neutral||(key&&!rec_held));
 if(!neutral&&!live)return;
 if(reset){aim_valid=0;carry_ready=0;grab_press_valid=0;if(root(x*x+z*z)<0.05f)return;center_yaw=angle(x,z);for(int i=0;i<3;i++)for(int j=0;j<4;j++)center_pose[i][j]=p.m[i][j];neutral=1;head_reset(&head_filter,0,0);log_line("HEAD: 6DoF reference set (F8 recenters)");}rec_held=key;
 float dt=head_elapsed_ms(reset);
 if(upright_portal_view&&pole_safe&&rotation_gain==100&&!head_tau&&!horizon_lock){
  if(continuous_tau){
   if(live){if(continuous_head_update(&continuous_head,p.m,dt,continuous_tau,continuous_limit,reset))++continuous_count;}
   else if(continuous_head.ready)micro_copy(p.m,continuous_head.m);
   micro_jitter.ready=0;
  }else{continuous_head.ready=0;if(live){if(micro_update(&micro_jitter,p.m,dt,micro_tau,reset))++micro_count;}else if(micro_jitter.ready)micro_copy(p.m,micro_jitter.r);}
 }else{continuous_head.ready=0;micro_jitter.ready=0;}
 float r[3][3];pose_relative(center_pose,p.m,r);
 /* Relative HMD orientation in Source axes. Columns are forward, left, up. */
 float h=root(r[0][2]*r[0][2]+r[2][2]*r[2][2]);
 float dy=angle(r[0][2],r[2][2]),dp=angle(r[1][2],h),dr=angle(-r[1][0],r[1][1]);
 /* In upright mode, derive pitch directly from gravity-aligned tracking
    space, not a possibly tilted recenter matrix. Keep only a yaw reference. */
 if(upright_portal_view){float level[3];
  if(pole_safe){pole_head_angles(&pole_tracking,p.m,center_yaw,reset,horizon_lock,level);
   static int was_alt;if(pole_tracking.alternate!=was_alt){was_alt=pole_tracking.alternate;log_line(was_alt?"HEAD: continuous over-vertical orientation branch":"HEAD: returned to principal orientation branch");}
  }else level_head_angles(p.m,center_yaw,head_filter.ready?head_filter.yaw:0.0f,horizon_lock,level);
  dp=level[0];dy=level[1];dr=level[2];if(reset)head_reset(&head_filter,dy,dp);
 }
 head_update(&head_filter,dy,dp,dt,(float)head_tau);
 if(head_tau){dy=head_filter.yaw;dp=head_filter.pitch;}
 /* Only change HMD rotation, not snap turns, game heading or hand tracking. */
 head_gain_apply(&head_gain,dy,dp,rotation_gain,reset,&dy,&dp);
 /* Portal transitions can inject upside-down game pitch and roll. Keep
    the transformed horizontal heading, but make world up the tracking base.
    Never recenter the physical HMD on portal crossings. */
 float raw_pitch=a[0],raw_roll=a[2];
 float base_yaw=snap_heading(prepare_camera_base(a,upright_portal_view),snap_offset);
 a[1]=base_yaw;
 body_yaw=base_yaw;body_stamp=ticks_ms();body_valid=1;
 if(upright_portal_view){a[0]=dp;a[1]=wrap(base_yaw+dy);a[2]=dr;}else apply_rotation(a,dp,dy,dr);
 if(upright_portal_view){
  static int corrected;int tilted=absf(wrap(raw_pitch))>15.0f||absf(wrap(raw_roll))>15.0f;
  if(tilted&&!corrected){log_line("HEAD: game camera tilt suppressed; physical HMD orientation retained");logfloat("HEAD: game pitch bits: ",raw_pitch);logfloat("HEAD: game roll bits: ",raw_roll);logfloat("HEAD: game heading bits: ",base_yaw);}
  if(!tilted&&corrected)log_line("HEAD: game camera returned to upright range");
  corrected=tilted;
 }
 if(position_enabled&&p.result==200){float off[3];float yaw=wrap(base_yaw-center_yaw);pose_translation(center_pose,p.m,cosine(yaw),sine(yaw),(float)units_per_meter,0.65f,off);for(int i=0;i<3;i++)origin[i]+=off[i];
  static int pos_logged;if(!pos_logged&&absf(off[0])+absf(off[1])+absf(off[2])>0.5f){pos_logged=1;log_line("HEAD: physical translation applied to camera origin");}
  if(view_hits%300==0){logfloat("HEAD: position X units bits: ",off[0]);logfloat("HEAD: position Y units bits: ",off[1]);logfloat("HEAD: position Z units bits: ",off[2]);}
 }
 if(upright_portal_view&&late_camera)publish_camera_full(a,origin,live?p.m:0,center_pose,center_yaw,base_yaw);
 if(!view_motion&&absf(dy)+absf(dp)+absf(dr)>1.0f){view_motion=1;log_line("HEAD: full rotational pose applied to camera setup");}
 if(view_hits%300==0){logfloat("HEAD: yaw delta float bits: ",dy);logfloat("HEAD: pitch delta float bits: ",dp);logfloat("HEAD: roll delta float bits: ",dr);}

}
static void install_view(void){
 if(view_installed||view_rejected)return;unsigned char *b=(unsigned char *)GetModuleHandleA("client.dll");if(!b)return;
 if(!p1_client(b)){view_rejected=1;log_line("P1 HEAD: client build mismatch; no camera hook installed");return;}
 void **v=(void **)(b+0x3fadac);unsigned char *f=b+0x10a380;
 if(v[0]!=b+0x22f330||v[16]!=b+0x16700||v[17]!=f||v[18]!=b+0x109fe0||f[0]!=0x55||f[1]!=0x8b||f[2]!=0xec||f[3]!=0x83||f[4]!=0xec||f[5]!=0x58||f[0x23c]!=0xc2||f[0x23d]!=4||f[0x23e]!=0){view_rejected=1;log_line("P1 HEAD: unexpected view table; no camera hook installed");return;}
 original_view=(ViewFn)f;if(patch(&v[17],hooked_view)){view_installed=1;log_line("P1 HEAD: OverrideView installed (slot 17, origin +0x40, angles +0x4c)");}else view_rejected=1;
}
static U frames;
/* A common symmetric tangent-space image, cropped separately to each
   eye's asymmetric projection, following the upstream Portal2VR method. */
static VRBounds eye_bounds[2]={{0,0,1,1},{0,0,1,1}};
static float half_x=1.0f,half_y=1.0f,fit_x=1.0f,fit_y=1.0f;
static float vr_fov,vr_aspect;
static AimMarker project_marker(const float *origin,const float *angles){
 AimMarker m={0};float point[3],basis[3][3];
 if(!reticle_enabled||!aim_enabled||!aim_installed||InterlockedCompareExchange(&reticle_lock,1,0)!=0)return m;
 int valid=reticle_sample.valid&&(DWORD)(ticks_ms()-reticle_sample.stamp)<200;
 if(valid)for(int i=0;i<3;i++)point[i]=reticle_sample.point[i];
 InterlockedExchange(&reticle_lock,0);if(!valid)return m;
 camera_basis(angles[0],angles[1],angles[2],basis);
 m.valid=aim_project(point,origin,basis,half_x,half_y,&m.u,&m.v);m.stamp=ticks_ms();return m;
}
static void save_marker(AimMarker *dst,AimMarker m){if(InterlockedCompareExchange(&marker_lock,1,0)==0){*dst=m;InterlockedExchange(&marker_lock,0);}}
static void draw_marker(AimMarker *src,U w,U h){
 AimMarker m={0};if(InterlockedCompareExchange(&marker_lock,1,0)!=0)return;m=*src;InterlockedExchange(&marker_lock,0);
 if(m.valid&&(DWORD)(ticks_ms()-m.stamp)<200){aim_draw(rgba,w,h,m.u,m.v);static int logged;if(!logged){logged=1;log_line("HUD: projected hand-aim reticle drawn");}}
}
static int projection_ready,render_installed,render_rejected,render_hits,full_logged,fit_logged;
static volatile LONG full_frame;
/* Present can run without a fresh main RenderView call (secondary views,
   menus, or multiple presents). Do not treat one missing call as a mode
   transition. Keep projection coverage through short gaps; return to fit
   only after two seconds without a validated main view. */
static int coverage_latched;
static DWORD coverage_last_ms;
static U coverage_misses;
static DWORD ticks_ms(void){
 typedef DWORD (WINAPI *TickFn)(void);
 static TickFn fn;
 if(!fn)fn=(TickFn)GetProcAddress(GetModuleHandleA("kernel32.dll"),"GetTickCount");
 return fn?fn():0;
}
static void record_frame_interval(void){
 typedef int (WINAPI *Counter)(long long *);static Counter counter;static long long freq,last;static int init;long long now;
 if(!init){init=1;HMODULE k=GetModuleHandleA("kernel32.dll");Counter f=(Counter)GetProcAddress(k,"QueryPerformanceFrequency");counter=(Counter)GetProcAddress(k,"QueryPerformanceCounter");if(!f||!f(&freq)||freq<=0)counter=0;}
 if(counter&&counter(&now)){if(last&&now>last)pacing_add(&pacing,(float)(now-last)*1000.0f/(float)freq);last=now;}
}
static int select_coverage(void){
 DWORD now=ticks_ms();
 if(InterlockedExchange(&full_frame,0)!=0){
  if(!coverage_latched)log_line("DISPLAY: full coverage latched after validated main view");
  coverage_latched=1;coverage_last_ms=now;coverage_misses=0;
 }else if(coverage_latched){
  ++coverage_misses;
  static int gap_logged;if(!gap_logged){gap_logged=1;log_line("DISPLAY: transient missing main view; holding full coverage");}
  if((DWORD)(now-coverage_last_ms)>=2000){
   coverage_latched=0;log_line("DISPLAY: no validated main view for 2000 ms; returning to fit");
  }
 }
 return coverage_latched;
}
/* Portal 1 CViewRender::RenderView slot 6: (CViewSetup&, clear, draw), ret 12. */
typedef void (__thiscall *RenderFn)(void *,void *,int,int);
static RenderFn original_render;
#include "stereo_math.h"
/* IVRSystem_022 slot 4 returns the eye-to-head rigid transform by value.
   Rift CV1 has parallel eye axes. Reject materially canted eye optics rather
   than silently using incorrect stereo projections. */
typedef struct {float m[3][4];} EyeMatrix;
static float eye_local[2][3];static int eye_setup_ready;
static int init_eye_offsets(void){
 if(eye_setup_ready)return 1;
 typedef EyeMatrix (WINAPI *GetEye)(int);
 EyeMatrix m[2];for(int e=0;e<2;e++){m[e]=((GetEye)sys[4])(e);
  for(int i=0;i<3;i++)for(int j=0;j<4;j++)if(!finitef(m[e].m[i][j])||(j<3&&absf(m[e].m[i][j]-(i==j?1.0f:0.0f))>0.025f)||(j==3&&absf(m[e].m[i][j])>0.1f))return 0;
  for(int i=0;i<3;i++)eye_local[e][i]=m[e].m[i][3];
 }
 float ipd=eye_local[1][0]-eye_local[0][0];if(ipd<0.045f||ipd>0.085f)return 0;
 if(ipd_override_mm){float center=(eye_local[0][0]+eye_local[1][0])*0.5f;ipd=(float)ipd_override_mm*0.001f;eye_local[0][0]=center-ipd*0.5f;eye_local[1][0]=center+ipd*0.5f;}
 logfloat("STEREO: IPD meters bits: ",ipd);eye_setup_ready=1;return 1;
}
/* Snapshot the completed eye into a distinct non-MSAA default-pool surface.
   Do not CPU-read inside RenderView. At Present we read both snapshots. */
/* Persistent per-eye surfaces: no allocation or destruction on each frame.
   Scale only the captured pixels, not the game camera/projection. */
static int snapshot_eye(void *d,int e){
 void *bb=0,*rt=0;SurfDesc sd;HR hr=-1;const char *stage="STEREO: GetBackBuffer failed: ";
 if(BAD(hr=V(d,18,GetBB)(d,0,0,0,&bb))||!bb)goto fail;
 typedef HR (WINAPI *GetRT)(void *,U,void **);
 stage="STEREO: GetRenderTarget failed: ";if(BAD(hr=V(d,38,GetRT)(d,0,&rt))||!rt)goto fail;
 stage="STEREO: render target is not backbuffer: ";if(rt!=bb){hr=-1;goto fail;}
 stage="STEREO: backbuffer description failed: ";if(BAD(hr=V(bb,12,GetDesc)(bb,&sd)))goto fail;
 if(sd.w!=tw||sd.h!=th||(sd.format!=21&&sd.format!=22)){hr=-1;goto fail;}
 U w=sd.w*eye_scale/100,h=sd.h*eye_scale/100;
 /* MSAA resolve and resize in a single StretchRect is not portable. */
 if(sd.multi){w=sd.w;h=sd.h;static int msaa_warned;if(!msaa_warned){msaa_warned=1;lognum("STEREO: MSAA forces full-size capture; multisample type: ",sd.multi);}}
 if(!w||!h){hr=-1;goto fail;}
 if(eye_w!=w||eye_h!=h||eye_format!=sd.format){reset_eye_cache();eye_w=w;eye_h=h;eye_format=sd.format;lognum("STEREO: cached eye width: ",w);lognum("STEREO: cached eye height: ",h);}
 stage="STEREO: CreateRenderTarget failed: ";if(!eye_surface[e]&&(BAD(hr=V(d,28,CreateRT)(d,w,h,sd.format,0,0,0,&eye_surface[e],0))||!eye_surface[e]))goto fail;
 stage="STEREO: StretchRect failed: ";hr=V(d,34,Stretch)(d,bb,0,eye_surface[e],0,(w!=sd.w||h!=sd.h)?2:0);
 if(BAD(hr)&&(w!=sd.w||h!=sd.h))hr=V(d,34,Stretch)(d,bb,0,eye_surface[e],0,1);
 if(BAD(hr))goto fail;
 release(rt);release(bb);return 1;
 fail:lognum(stage,(U)hr);release(rt);release(bb);return 0;
}

static void __fastcall hooked_render(void *o,void *unused,void *setup,int clear,int draw){
 (void)unused;
 if(!render_hits++)log_line("DISPLAY: RenderView hook called");
 if(stereo_in_render){original_render(o,setup,clear,draw);return;}
 if(!setup||!projection_ready||!view_hits||!neutral||!tw||!th){original_render(o,setup,clear,draw);return;}
 unsigned char *v=(unsigned char *)setup;
 int *rect=(int *)v;
 float *fov=(float *)(v+0x38),*aspect=(float *)(v+0x6c);
 /* Only the full-size perspective main view, never portal subviews or ortho. */
 if(v[0x24]||rect[7]!=0||rect[0]!=0||rect[2]!=0||rect[4]!=(int)tw||rect[6]!=(int)th||!finitef(*fov)||*fov<20||*fov>170||!finitef(*aspect)||*aspect<0||*aspect>5){
  if(!fit_logged){fit_logged=1;log_line("DISPLAY: secondary or invalid view ignored; coverage latch unchanged");lognum("DISPLAY: view x: ",rect[0]);lognum("DISPLAY: view y: ",rect[2]);lognum("DISPLAY: view width: ",rect[4]);lognum("DISPLAY: view height: ",rect[6]);logfloat("DISPLAY: original FOV bits: ",*fov);logfloat("DISPLAY: original aspect bits: ",*aspect);}
  original_render(o,setup,clear,draw);return;
 }
 float old_fov=*fov,old_aspect=*aspect;
 float *main_angles=(float *)(v+0x4c),*main_origin=(float *)(v+0x40),old_angles[3],old_origin[3];
 CameraSample sample;int camera_corrected=0,tag=0;
 if(upright_portal_view&&late_camera&&read_camera(main_origin,&sample)){
  for(int i=0;i<3;i++){old_angles[i]=main_angles[i];old_origin[i]=main_origin[i];main_angles[i]=sample.angles[i];}
  camera_corrected=1;static int late_logged;if(!late_logged){late_logged=1;log_line("HEAD: gravity-aligned orientation applied at main RenderView");}
  /* No late replacement for user-selected nonlinear or filtered tracking. */
  tag=sample.pose_valid&&rotation_gain==100&&!head_tau&&!horizon_lock&&pole_safe&&position_enabled&&!continuous_tau&&!micro_tau;
  if(tag&&late_pose_refresh&&sys&&!micro_tau&&!continuous_tau){
   Pose fresh={0};((void (WINAPI *)(int,float,Pose *,U))sys[11])(1,(float)head_prediction_ms*.001f,&fresh,1);
   if(fresh.valid&&fresh.connected&&fresh.result==200&&comfort_matrix_valid(fresh.m)&&comfort_late_near(sample.m,fresh.m)){
    PoleTracking local={wrap(sample.angles[1]-sample.base),sample.angles[0],sample.angles[2],1,0};float a[3],before[3],after[3];
    pole_head_angles(&local,fresh.m,sample.center,0,0,a);
    float yaw=wrap(sample.base-sample.center),cy=cosine(yaw),sy=sine(yaw);
    pose_translation(sample.reference,sample.m,cy,sy,(float)units_per_meter,.65f,before);
    pose_translation(sample.reference,fresh.m,cy,sy,(float)units_per_meter,.65f,after);
    main_angles[0]=a[0];main_angles[1]=wrap(sample.base+a[1]);main_angles[2]=a[2];
    for(int i=0;i<3;i++){main_origin[i]+=after[i]-before[i];for(int j=0;j<4;j++)sample.m[i][j]=fresh.m[i][j];}
    ++late_refresh_count;static int logged;if(!logged){logged=1;log_line("HEAD: fresh physical pose sampled at main render");}
   }
  }
 }
 *fov=vr_fov;*aspect=vr_aspect;
 save_marker(&mono_marker,project_marker((float *)(v+0x40),main_angles));
 if(!full_logged){full_logged=1;logfloat("DISPLAY: original horizontal FOV bits: ",old_fov);logfloat("DISPLAY: original aspect bits: ",old_aspect);logfloat("DISPLAY: VR horizontal FOV bits: ",vr_fov);logfloat("DISPLAY: VR aspect bits: ",vr_aspect);log_line("DISPLAY: full-coverage camera projection applied");}
 /* Use one tracking sample from OverrideView for both eyes. Keep the
    existing symmetric overscan projection and per-eye compositor crops. */
 if(stereo_enabled&&!stereo_failed&&active_device&&(DWORD)InterlockedCompareExchange(&present_thread,0,0)==current_thread()&&init_eye_offsets()){
  float *origin=(float *)(v+0x40),*angles=(float *)(v+0x4c),base[3],a[3],basis[3][3];
  for(int i=0;i<3;i++){base[i]=origin[i];a[i]=angles[i];}
  camera_basis(a[0],a[1],a[2],basis);
  drop_pair();stereo_in_render=1;int ok=1;
  for(int e=0;e<2;e++){
   float shift[3];stereo_offset(basis,eye_local[e],(float)units_per_meter,shift);
   for(int i=0;i<3;i++){origin[i]=base[i]+shift[i];angles[i]=a[i];}
   *fov=vr_fov;*aspect=vr_aspect;
   save_marker(&eye_marker[e],project_marker(origin,angles));
   original_render(o,setup,clear|3,draw);
   if(!snapshot_eye(active_device,e)){ok=0;break;}
  }
  for(int i=0;i<3;i++){origin[i]=base[i];angles[i]=a[i];}
  *fov=vr_fov;*aspect=vr_aspect;
  if(ok){pair_thread=current_thread();stereo_pair=1;++pairs_captured;static int paired;if(!paired){paired=1;log_line("STEREO: two independent eye renders captured");}}
  else{drop_pair();InterlockedExchange(&stereo_failed,1);log_line("STEREO: snapshot failed; reverting to center camera for this session");original_render(o,setup,clear|3,draw);}
  stereo_in_render=0;
 }else{
  if(stereo_enabled&&!stereo_failed&&active_device&&(DWORD)InterlockedCompareExchange(&present_thread,0,0)!=current_thread()){++thread_misses;static int thread_warned;if(!thread_warned){thread_warned=1;log_line("STEREO: render and Present threads differ; retaining mono on this view");}}
  if(stereo_enabled&&!stereo_failed&&active_device&&(DWORD)InterlockedCompareExchange(&present_thread,0,0)==current_thread()&&!eye_setup_ready){InterlockedExchange(&stereo_failed,1);log_line("STEREO: unsupported eye transforms; retaining mono");}
  original_render(o,setup,clear,draw);
 }
 publish_rendered_pose(tag?sample.m:0);
 if(camera_corrected)for(int i=0;i<3;i++){main_angles[i]=old_angles[i];main_origin[i]=old_origin[i];}
 *fov=old_fov;*aspect=old_aspect;
 InterlockedExchange(&full_frame,1);
}
static void install_render(void){
 if(render_installed||render_rejected||!view_installed)return;
 unsigned char *b=(unsigned char *)GetModuleHandleA("client.dll");if(!b)return;
 if(!p1_client(b)){render_rejected=1;return;}
 void **v=(void **)(b+0x3da768);unsigned char *f=b+0x1e3e60;
 if(v[5]!=b+0x1cc690||v[6]!=f||v[7]!=b+0x1cc180||f[0]!=0x55||f[1]!=0x8b||f[2]!=0xec||f[3]!=0x81||f[4]!=0xec||f[5]!=0xfc||f[6]!=1||f[0xeb8]!=0xc2||f[0xeb9]!=0x0c||f[0xeba]!=0){render_rejected=1;log_line("P1 DISPLAY: RenderView signature mismatch");return;}
 original_render=(RenderFn)f;if(patch(&v[6],hooked_render)){render_installed=1;log_line("P1 DISPLAY: RenderView hook installed (3 arguments)");}else render_rejected=1;
}
static float minf(float a,float b){return a<b?a:b;}
static float maxf(float a,float b){return a>b?a:b;}
static void get_eye_projection(void){
 float q[2][4];typedef void (WINAPI *Proj)(int,float *,float *,float *,float *);
 for(int e=0;e<2;e++){
  ((Proj)sys[2])(e,&q[e][0],&q[e][1],&q[e][2],&q[e][3]);
  for(int j=0;j<4;j++)if(!finitef(q[e][j])||absf(q[e][j])>10.0f){log_line("DISPLAY: invalid eye projection; using symmetric fallback");return;}
  if(q[e][0]>=-0.1f||q[e][1]<=0.1f||q[e][2]>=-0.1f||q[e][3]<=0.1f){log_line("DISPLAY: unexpected eye projection; using symmetric fallback");return;}
 }
 half_x=maxf(maxf(-q[0][0],q[0][1]),maxf(-q[1][0],q[1][1]));
 half_y=maxf(maxf(-q[0][2],q[0][3]),maxf(-q[1][2],q[1][3]));
 fit_x=minf(minf(-q[0][0],q[0][1]),minf(-q[1][0],q[1][1]));
 fit_y=minf(minf(-q[0][2],q[0][3]),minf(-q[1][2],q[1][3]));
 for(int e=0;e<2;e++){
  eye_bounds[e].u0=0.5f+0.5f*q[e][0]/half_x;
  eye_bounds[e].u1=0.5f+0.5f*q[e][1]/half_x;
  eye_bounds[e].v0=0.5f-0.5f*q[e][3]/half_y;
  eye_bounds[e].v1=0.5f-0.5f*q[e][2]/half_y;
  log_line(e?"DISPLAY: RIGHT eye bounds (float bits)":"DISPLAY: LEFT eye bounds (float bits)");
  logfloat(" uMin: ",eye_bounds[e].u0);logfloat(" uMax: ",eye_bounds[e].u1);
  logfloat(" vMin: ",eye_bounds[e].v0);logfloat(" vMax: ",eye_bounds[e].v1);
 }
 log_line("DISPLAY: separate asymmetric eye bounds initialized");
 vr_fov=2.0f*angle(half_x,1.0f);vr_aspect=half_x/half_y;
 if(finitef(vr_fov)&&finitef(vr_aspect)&&vr_fov>40&&vr_fov<160&&vr_aspect>0.3f&&vr_aspect<3.0f)projection_ready=1;
 logfloat("DISPLAY: target horizontal FOV bits: ",vr_fov);logfloat("DISPLAY: target aspect bits: ",vr_aspect);
}
static int upload_eye(void *d,int e){
 void **texture=&eye_tex[e];Locked lk;HR hr=-1;const char *stage="STEREO: missing eye surface: ";
 if(!eye_surface[e]||!eye_w||!eye_h)goto fail;
 stage="STEREO: CreateOffscreenPlainSurface failed: ";if(!eye_cpu[e]&&(BAD(hr=V(d,36,CreateOff)(d,eye_w,eye_h,eye_format,2,&eye_cpu[e],0))||!eye_cpu[e]))goto fail;
 void *cpu=eye_cpu[e];
 stage="STEREO: GetRenderTargetData failed: ";if(BAD(hr=V(d,32,CopyRT)(d,eye_surface[e],cpu)))goto fail;
 if(!*texture){TexDesc td={eye_w,eye_h,1,1,28,1,0,0,0x28,0,0};stage="STEREO: CreateTexture2D failed: ";if(BAD(hr=V(dev11,5,CreateTex)(dev11,&td,0,texture))||!*texture)goto fail;}
 stage="STEREO: allocation failed: ";if(!reserve_rgba(eye_w*eye_h*4))goto fail;
 stage="STEREO: LockRect failed: ";if(BAD(hr=V(cpu,13,Lock)(cpu,&lk,0,0x10)))goto fail;
 if(!lk.bits||lk.pitch<(int)(eye_w*4)){V(cpu,14,Unlock)(cpu);hr=-1;goto fail;}
 for(U y=0;y<eye_h;y++){U *dst=(U *)(rgba+y*eye_w*4);const U *src=(const U *)((const unsigned char *)lk.bits+y*(U)lk.pitch);for(U x=0;x<eye_w;x++){U c=src[x];dst[x]=0xff000000u|((c&0xffu)<<16)|(c&0xff00u)|((c>>16)&0xffu);}}
 V(cpu,14,Unlock)(cpu);draw_marker(&eye_marker[e],eye_w,eye_h);V(ctx11,48,Update)(ctx11,*texture,0,0,rgba,eye_w*4,0);return 1;
 fail:lognum(stage,(U)hr);return 0;
}
static int submit_eye_with_pose(int eye,void *tex,const float m[3][4]){
 typedef int (WINAPI *Submit)(int,void *,VRBounds *,int);
 if(m){VRTexturePose t={{tex,0,1},{{0}}};for(int i=0;i<3;i++)for(int j=0;j<4;j++)t.m[i][j]=m[i][j];return ((Submit)comp[5])(eye,&t,&eye_bounds[eye],8);}
 VRTexture t={tex,0,1};return ((Submit)comp[5])(eye,&t,&eye_bounds[eye],0);
}
static void record_pose_submit(int tagged,int error){
 if(tagged&&error){pose_submit_failed=1;lognum("HEAD: explicit render pose rejected; legacy submit next frame: ",error);}
 else if(!error){if(tagged){++tagged_count;static int logged;if(!logged){logged=1;log_line("HEAD: compositor received actual render pose");}}else ++untagged_count;}
}
static int submit_stereo(void *d,const float m[3][4]){
 if(!upload_eye(d,0)||!upload_eye(d,1)){InterlockedExchange(&stereo_failed,1);log_line("STEREO: eye upload failed; reverting to mono next frame");return 0;}
 int hr=sync_before_submit();
 if(hr){lognum("STEREO: WaitGetPoses error: ",hr);return 0;}
 m=sync_submit_matrix(m);
 int left=submit_eye_with_pose(0,eye_tex[0],m),right=left?left:submit_eye_with_pose(1,eye_tex[1],m);record_pose_submit(m!=0,left?left:right);
 if(left||right){lognum("STEREO: left submit: ",left);lognum("STEREO: right submit: ",right);InterlockedExchange(&stereo_failed,1);return 0;}
 if(!compositor_sync)((void (WINAPI *)(void))comp[8])();stereo_submitted=1;last_stereo_ms=ticks_ms();consecutive_stale=0;++pairs_submitted;static int success;if(!success){success=1;log_line("SUCCESS: independent LEFT and RIGHT eye textures submitted (STEREO TEST)");}return 1;
}
static void frame(void *d){
 if(stereo_in_render)return;
 install_view();install_render();if(!view_installed||!render_installed)return;
 if(active_device!=d){reset_eye_cache();reset_mono_cache();tw=th=0;stereo_submitted=0;if(active_device)release(active_device);active_device=d;V(d,1,ReleaseFn)(d);}
 InterlockedExchange(&present_thread,(LONG)current_thread());
 if(!start_vr()||!start_d3d11())return;configure_head();if(compositor_sync)sync_after_requested=1;if(!frames)get_eye_projection();++frames;static DWORD sample_ms;if(frames%120==1){DWORD now=ticks_ms();if(sample_ms){lognum("FRAME: elapsed ms for last 120 capture attempts: ",now-sample_ms);lognum("STEREO: fresh pairs captured in interval: ",pairs_captured);lognum("STEREO: fresh pairs submitted in interval: ",pairs_submitted);lognum("STEREO: stale presents in interval: ",pairs_stale);lognum("STEREO: render thread mismatches in interval: ",thread_misses);pairs_captured=pairs_submitted=pairs_stale=thread_misses=0;lognum("PERF: mono frames submitted in interval: ",mono_success);if(mono_success){lognum("PERF: average mono copy/upload ms: ",mono_copy_ms/mono_success);lognum("PERF: average mono compositor wait ms: ",mono_wait_ms/mono_success);}lognum("PERF: peak mono capture+submit ms: ",mono_peak_ms);if(compositor_sync){lognum("SYNC: compositor waits in interval: ",sync_waits);lognum("SYNC: wait errors in interval: ",sync_wait_errors);if(sync_waits)lognum("SYNC: average wait ms: ",sync_wait_total/sync_waits);lognum("SYNC: peak wait ms: ",sync_wait_peak);lognum("SYNC: cached camera pose reads: ",(U)InterlockedExchange(&sync_reads,0));lognum("SYNC: independent pose fallbacks: ",(U)InterlockedExchange(&sync_fallbacks,0));lognum("SYNC: verified implicit-pose submits: ",sync_implicit_matches);lognum("SYNC: unverified submits: ",sync_untagged);sync_waits=sync_wait_errors=sync_wait_total=sync_wait_peak=sync_implicit_matches=sync_untagged=0;}lognum("HEAD: rejected discontinuous poses total: ",rejected_head_samples);lognum("HEAD: micro-jitter filtered samples total: ",micro_count);lognum("HEAD: continuous filtered samples total: ",continuous_count);lognum("PERF: successful mono submit intervals: ",pacing.intervals);if(pacing.intervals){lognum("PERF: average successful submit interval ms x100: ",(U)(100*pacing.total/pacing.intervals));lognum("PERF: peak successful submit interval ms x100: ",(U)(100*pacing.peak));lognum("PERF: intervals over 15 ms: ",pacing.over15);lognum("PERF: intervals over 25 ms: ",pacing.over25);lognum("PERF: intervals over 40 ms: ",pacing.over40);}pacing=(FramePacing){0};lognum("HEAD: late refreshes in interval: ",late_refresh_count);lognum("HEAD: explicit pose frames in interval: ",tagged_count);lognum("HEAD: legacy pose frames in interval: ",untagged_count);mono_peak_ms=late_refresh_count=tagged_count=untagged_count=0;mono_success=mono_copy_ms=mono_wait_ms=0;}sample_ms=now;}install_view();install_render();install_gunview();int full=select_coverage();float render_m[3][4];int tagged=take_rendered_pose(render_m)&&full;if(frames%300==0){lognum("FRAME: captured frame count: ",frames);lognum("HEAD: camera hook calls: ",view_hits);}if(stereo_pair){
  if(pair_thread!=current_thread()){
   drop_pair();InterlockedExchange(&stereo_failed,1);
   log_line("STEREO: pair belongs to a different thread; live mono fallback latched");
  }else{
   int ok=submit_stereo(d,tagged?render_m:0);drop_pair();
   if(ok)return;
   InterlockedExchange(&stereo_failed,1);
   log_line("STEREO: pair submission failed; live mono fallback latched");
   /* WaitGetPoses/Submit may already have been called. Start mono next Present. */
   return;
  }
 }
 drop_pair();
 /* Avoid one-off mode changes but never hold an old stereo pair indefinitely. */
 if(stereo_submitted&&stereo_enabled&&!stereo_failed&&full){
  ++pairs_stale;++consecutive_stale;
  if(!stereo_stall(ticks_ms(),last_stereo_ms,consecutive_stale))return;
  InterlockedExchange(&stereo_failed,1);
  log_line("STEREO: fresh-pair watchdog expired; live mono fallback latched until restart");
  lognum("STEREO: consecutive missing pairs: ",consecutive_stale);
  lognum("STEREO: elapsed ms since fresh pair: ",ticks_ms()-last_stereo_ms);
 }
 consecutive_stale=0;
 stereo_submitted=0;void *bb=0,*source=0,*cpu=0;SurfDesc sd;Locked lk;HR hr=0;const char *stage="GetBackBuffer";DWORD copy_start=ticks_ms(),copy_end=0,wait_start=0,wait_end=0;
 hr=V(d,18,GetBB)(d,0,0,0,&bb);if(BAD(hr)||!bb)goto done;
 stage="GetDesc";hr=V(bb,12,GetDesc)(bb,&sd);if(BAD(hr))goto done;
 if(sd.format!=21&&sd.format!=22){stage="Unsupported D3D9 format";hr=sd.format;goto done;}
 if(!sd.w||!sd.h||sd.w>8192||sd.h>8192){stage="Invalid backbuffer size";hr=-1;goto done;}
 /* Main-view guards always use the original backbuffer dimensions. */
 tw=sd.w;th=sd.h;
 if(mono_src_w!=sd.w||mono_src_h!=sd.h||mono_format!=sd.format||mono_multi!=sd.multi||mono_quality!=sd.quality){
  reset_mono_cache();mono_src_w=sd.w;mono_src_h=sd.h;mono_format=sd.format;mono_multi=sd.multi;mono_quality=sd.quality;
  lognum("Backbuffer width: ",tw);lognum("Backbuffer height: ",th);lognum("D3D9 backbuffer format: ",sd.format);
 }
 source=bb;
 if(sd.multi){
  stage="Create cached mono resolve";if(!mono_resolve&&(BAD(hr=V(d,28,CreateRT)(d,sd.w,sd.h,sd.format,0,0,0,&mono_resolve,0))||!mono_resolve))goto done;
  stage="Resolve mono MSAA";hr=V(d,34,Stretch)(d,bb,0,mono_resolve,0,0);if(BAD(hr))goto done;source=mono_resolve;
 }
 U w=sd.w,h=sd.h;
 if(mono_scale<100&&!mono_scale_failed){
  w=capture_dimension(sd.w,mono_scale);h=capture_dimension(sd.h,mono_scale);
  if(!mono_scaled){hr=V(d,28,CreateRT)(d,w,h,sd.format,0,0,0,&mono_scaled,0);}
  if(mono_scaled&&!BAD(hr)){hr=V(d,34,Stretch)(d,source,0,mono_scaled,0,2);if(BAD(hr))hr=V(d,34,Stretch)(d,source,0,mono_scaled,0,1);}
  if(!mono_scaled||BAD(hr)){release(mono_scaled);mono_scaled=0;mono_scale_failed=1;w=sd.w;h=sd.h;log_line("PERF: scaled capture unsupported; using full-size cached capture");}else source=mono_scaled;
 }
 if(mono_w!=w||mono_h!=h){release(mono_cpu);mono_cpu=0;mono_w=w;mono_h=h;lognum("PERF: mono capture width: ",w);lognum("PERF: mono capture height: ",h);}
 stage="Create cached mono readback";if(!mono_cpu&&(BAD(hr=V(d,36,CreateOff)(d,w,h,sd.format,2,&mono_cpu,0))||!mono_cpu))goto done;cpu=mono_cpu;
 stage="GetRenderTargetData";hr=V(d,32,CopyRT)(d,source,cpu);if(BAD(hr))goto done;
 U format=28;if(!tex11||mono_tex_w!=w||mono_tex_h!=h||tf!=format){release(tex11);release(tex_right);tex11=tex_right=0;TexDesc td={w,h,1,1,format,1,0,0,0x28,0,0};stage="CreateTexture2D";hr=V(dev11,5,CreateTex)(dev11,&td,0,&tex11);if(BAD(hr)||!tex11)goto done;mono_tex_w=w;mono_tex_h=h;tf=format;lognum("D3D11 upload format: ",format);}
 /* From here, sd is the upload size, not the main render size. */
 sd.w=w;sd.h=h;
 stage="RGBA allocation";if(!reserve_rgba(w*h*4)){hr=-1;goto done;}
 stage="LockRect";hr=V(cpu,13,Lock)(cpu,&lk,0,0x10);if(BAD(hr))goto done;
 if(!lk.bits||lk.pitch<(int)(w*4)){V(cpu,14,Unlock)(cpu);stage="Invalid readback pitch";hr=-1;goto done;}

 /* Preserve the source aspect in tangent space, not in pixel space.
    Fit within the intersection of both eye frusta to avoid clipping. */
 float source_aspect=(float)sd.w/(float)sd.h;
 float image_half_y=0.80f*minf(fit_y,fit_x/source_aspect);
 float image_half_x=image_half_y*source_aspect;
 U dw=(U)((float)sd.w*image_half_x/half_x),dh=(U)((float)sd.h*image_half_y/half_y);
 if(!dw)dw=1;if(!dh)dh=1;if(dw>sd.w)dw=sd.w;if(dh>sd.h)dh=sd.h;
 if(full){dw=sd.w;dh=sd.h;}
 U ox=(sd.w-dw)/2,oy=(sd.h-dh)/2;
 if(full){
  for(U y=0;y<sd.h;y++){U *dst=(U *)(rgba+y*sd.w*4);const U *src=(const U *)((const unsigned char *)lk.bits+y*(U)lk.pitch);
   for(U x=0;x<sd.w;x++){U c=src[x];dst[x]=0xff000000u|((c&0xffu)<<16)|(c&0xff00u)|((c>>16)&0xffu);}}
 }else for(U y=0;y<sd.h;y++){unsigned char *dst=rgba+y*sd.w*4;int inside=y>=oy&&y<oy+dh;const unsigned char *src=inside?(const unsigned char *)lk.bits+((y-oy)*sd.h/dh)*(U)lk.pitch:0;
  for(U x=0;x<sd.w;x++){if(inside&&x>=ox&&x<ox+dw){const unsigned char *pix=src+((x-ox)*sd.w/dw)*4;dst[0]=pix[2];dst[1]=pix[1];dst[2]=pix[0];}else dst[0]=dst[1]=dst[2]=0;dst[3]=255;dst+=4;}}
 static int last_full=-1;
 if(full!=last_full){last_full=full;log_line(full?"DISPLAY: full-coverage mono texture":"DISPLAY: safe centered fit texture");lognum("DISPLAY: image width: ",dw);lognum("DISPLAY: image height: ",dh);}

 V(cpu,14,Unlock)(cpu);if(full)draw_marker(&mono_marker,sd.w,sd.h);V(ctx11,48,Update)(ctx11,tex11,0,0,rgba,sd.w*4,0);
 /* WaitGetPoses with a correctly sized, aligned array of 64 TrackedDevicePose_t structs. */
 copy_end=ticks_ms();wait_start=copy_end;stage="WaitGetPoses";hr=sync_before_submit();if(hr)goto done;wait_end=ticks_ms();
 const float (*submit_m)[4]=sync_submit_matrix(tagged?render_m:0);tagged=submit_m!=0;
 stage="Submit left: ";hr=submit_eye_with_pose(0,tex11,submit_m);if(hr){record_pose_submit(tagged,hr);goto done;}stage="Submit right: ";hr=submit_eye_with_pose(1,tex11,submit_m);record_pose_submit(tagged,hr);if(hr)goto done;if(!compositor_sync)((void (WINAPI *)(void))comp[8])();++mono_success;record_frame_interval();U total=ticks_ms()-copy_start;if(total>mono_peak_ms)mono_peak_ms=total;mono_copy_ms+=copy_end-copy_start;mono_wait_ms+=wait_end-wait_start;if(!frame_logged){log_line("SUCCESS: mono frame submitted with separate eye projection bounds");frame_logged=1;}static int full_submitted;if(full&&!full_submitted){full_submitted=1;log_line("SUCCESS: full-coverage mono frame submitted to both eyes");}goto cleanup;
 done: if(last_failure!=stage||last_error!=hr){lognum(stage,(U)hr);last_failure=stage;last_error=hr;}
 cleanup: release(bb);
}
/* Standard and Ex devices share the inherited COM layout. Use the exact
   Ex ABI for additional methods and avoid double capture on nested Present. */
typedef HR (WINAPI *Present)(void *,const void *,const void *,void *,const void *);
typedef HR (WINAPI *PresentEx)(void *,const void *,const void *,void *,const void *,U);
typedef HR (WINAPI *CreateDevice)(void *,U,U,void *,U,void *,void **);
typedef HR (WINAPI *CreateDeviceEx)(void *,U,U,void *,U,void *,void *,void **);
typedef HR (WINAPI *GetSC)(void *,U,void **);
typedef HR (WINAPI *SCPresent)(void *,const void *,const void *,void *,const void *,U);
typedef HR (WINAPI *ResetFn)(void *,void *);
typedef HR (WINAPI *ResetExFn)(void *,void *,void *);
static int patch(void **slot,void *hook){typedef int (WINAPI *Protect)(void *,U,U,U *);Protect protect=(Protect)GetProcAddress(GetModuleHandleA("kernel32.dll"),"VirtualProtect");U old,tmp;if(!protect||!protect(slot,4,0x40,&old))return 0;*slot=hook;protect(slot,4,old,&tmp);return 1;}
#include "d3d9_hooks.h"
static HookTable d3d_hooks;
static volatile LONG d3d_hook_lock;
static int hook_method(void *o,U index,void *hook,const char *msg){
 if(!o)return 0;void **slot=&(*(void ***)o)[index];
 while(InterlockedCompareExchange(&d3d_hook_lock,1,0)!=0)Sleep(0);
 int result=hook_register(&d3d_hooks,slot,hook,patch);
 InterlockedExchange(&d3d_hook_lock,0);
 if(result==1)log_line(msg);else if(!result)log_line("P1 ERROR: D3D9 method hook could not be installed");
 return result!=0;
}
static void *original_method(void *o,U index){return hook_original(&d3d_hooks,&(*(void ***)o)[index]);}
static void capture_reset(void){publish_rendered_pose(0);reset_eye_cache();reset_mono_cache();stereo_submitted=0;tw=th=0;}
static HR WINAPI hooked_reset(void *d,void *params){ResetFn fn=(ResetFn)original_method(d,16);if(!fn)return (HR)0x8876086cu;capture_reset();return fn(d,params);}
static HR WINAPI hooked_reset_ex(void *d,void *params,void *mode){ResetExFn fn=(ResetExFn)original_method(d,132);if(!fn)return (HR)0x8876086cu;capture_reset();log_line("P1 EX: ResetEx called; capture surfaces invalidated");return fn(d,params,mode);}
static HR WINAPI hooked_present(void *d,const void *a,const void *b,void *c,const void *e){Present fn=(Present)original_method(d,17);if(!fn)return (HR)0x8876086cu;int own=InterlockedCompareExchange(&busy,1,0)==0;if(own)frame(d);HR hr=fn(d,a,b,c,e);if(own){sync_after_present();InterlockedExchange(&busy,0);}return hr;}
static HR WINAPI hooked_present_ex(void *d,const void *a,const void *b,void *c,const void *e,U flags){PresentEx fn=(PresentEx)original_method(d,121);if(!fn)return (HR)0x8876086cu;int own=InterlockedCompareExchange(&busy,1,0)==0;if(own){static int logged;if(!logged){logged=1;log_line("P1 EX: PresentEx called; entering VR capture");}frame(d);}HR hr=fn(d,a,b,c,e,flags);if(own){sync_after_present();InterlockedExchange(&busy,0);}return hr;}
static HR WINAPI hooked_sc(void *s,const void *a,const void *b,void *c,const void *e,U flags){SCPresent fn=(SCPresent)original_method(s,3);if(!fn)return (HR)0x8876086cu;int own=InterlockedCompareExchange(&busy,1,0)==0;void *d=0;if(own){typedef HR (WINAPI *GetDev)(void *,void **);if(!BAD(V(s,8,GetDev)(s,&d))&&d){frame(d);release(d);}}HR hr=fn(s,a,b,c,e,flags);if(own){sync_after_present();InterlockedExchange(&busy,0);}return hr;}
static void hook_device(void *d,void *window,int ex){
 set_owner(window);
 hook_method(d,16,hooked_reset,"D3D9 device Reset hook installed");
 hook_method(d,17,hooked_present,"D3D9 device Present hook installed");
 if(ex){hook_method(d,121,hooked_present_ex,"P1 EX: PresentEx hook installed (slot 121)");hook_method(d,132,hooked_reset_ex,"P1 EX: ResetEx hook installed (slot 132)");}
 void *s=0;if(!BAD(V(d,14,GetSC)(d,0,&s))&&s){hook_method(s,3,hooked_sc,"D3D9 swapchain Present hook installed");release(s);}
}
static HR WINAPI hooked_create(void *o,U a,U b,void *c,U e,void *p,void **d){CreateDevice fn=(CreateDevice)original_method(o,16);if(!fn)return (HR)0x8876086cu;HR hr=fn(o,a,b,c,e,p,d);if(!BAD(hr)&&d&&*d)hook_device(*d,c,0);return hr;}
static HR WINAPI hooked_create_ex(void *o,U a,U b,void *c,U e,void *p,void *mode,void **d){CreateDeviceEx fn=(CreateDeviceEx)original_method(o,20);if(!fn)return (HR)0x8876086cu;HR hr=fn(o,a,b,c,e,p,mode,d);if(!BAD(hr)&&d&&*d){log_line("P1 EX: CreateDeviceEx succeeded");hook_device(*d,c,1);}else lognum("P1 EX: CreateDeviceEx failed: ",hr);return hr;}
void *WINAPI ProxyCreate9(unsigned version){HMODULE m=system_d3d();if(!m)return 0;typedef void *(WINAPI *Fn)(unsigned);Fn f=(Fn)GetProcAddress(m,"Direct3DCreate9");if(!f)return 0;void *r=f(version);if(r)hook_method(r,16,hooked_create,"Portal1 Alpha4: D3D9 CreateDevice hook installed");return r;}

void WINAPI ProxySetOptions(DWORD options){HMODULE m=system_d3d(); if(m){typedef void (WINAPI *Fn)(DWORD); Fn f=(Fn)GetProcAddress(m,"D3DPERF_SetOptions"); if(f)f(options);}}
int WINAPI DllMain(HMODULE h,DWORD reason,void *reserved){(void)reserved;if(reason==1)self=h;return 1;}
void * __cdecl memcpy(void *dst,const void *src,unsigned n){unsigned char *d=dst;const unsigned char *s=src;while(n--)*d++=*s++;return dst;}

int _fltused=0;

/* Additional standard D3D9 exports, forwarded without engine-specific assumptions. */
int WINAPI ProxyBeginEvent(DWORD color,const unsigned short *name){typedef int (WINAPI *F)(DWORD,const unsigned short *);HMODULE m=system_d3d();F f=m?(F)GetProcAddress(m,"D3DPERF_BeginEvent"):0;return f?f(color,name):-1;}
int WINAPI ProxyEndEvent(void){typedef int (WINAPI *F)(void);HMODULE m=system_d3d();F f=m?(F)GetProcAddress(m,"D3DPERF_EndEvent"):0;return f?f():-1;}
DWORD WINAPI ProxyGetStatus(void){typedef DWORD (WINAPI *F)(void);HMODULE m=system_d3d();F f=m?(F)GetProcAddress(m,"D3DPERF_GetStatus"):0;return f?f():0;}
int WINAPI ProxyQueryRepeatFrame(void){typedef int (WINAPI *F)(void);HMODULE m=system_d3d();F f=m?(F)GetProcAddress(m,"D3DPERF_QueryRepeatFrame"):0;return f?f():0;}
void WINAPI ProxySetMarker(DWORD color,const unsigned short *name){typedef void (WINAPI *F)(DWORD,const unsigned short *);HMODULE m=system_d3d();F f=m?(F)GetProcAddress(m,"D3DPERF_SetMarker"):0;if(f)f(color,name);}
void WINAPI ProxySetRegion(DWORD color,const unsigned short *name){typedef void (WINAPI *F)(DWORD,const unsigned short *);HMODULE m=system_d3d();F f=m?(F)GetProcAddress(m,"D3DPERF_SetRegion"):0;if(f)f(color,name);}
HR WINAPI ProxyCreate9Ex(unsigned version,void **out){typedef HR (WINAPI *F)(unsigned,void **);HMODULE m=system_d3d();F f=m?(F)GetProcAddress(m,"Direct3DCreate9Ex"):0; if(!f)return (HR)0x80004001u;HR hr=f(version,out);if(!BAD(hr)&&out&&*out){log_line("P1 EX: Direct3DCreate9Ex succeeded");hook_method(*out,16,hooked_create,"P1 EX: inherited CreateDevice hook installed");hook_method(*out,20,hooked_create_ex,"P1 EX: CreateDeviceEx hook installed (slot 20)");}else lognum("P1 EX: Direct3DCreate9Ex failed: ",hr);return hr;}
