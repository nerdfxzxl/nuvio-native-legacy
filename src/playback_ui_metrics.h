#ifndef NV_PLAYBACK_UI_METRICS_H
#define NV_PLAYBACK_UI_METRICS_H
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <SDL2/SDL.h>
#define NV_UI_METRIC_N 7
#define NV_UI_DETAILS_N 16
#define NV_UI_DETAIL_LEN 160
#if defined(NV_ANDROID) && defined(__ANDROID__)
#include <jni.h>
#include <SDL2/SDL_system.h>
static inline int nv_ui_memory(int64_t out[NV_UI_METRIC_N]) {
  static int64_t cache[NV_UI_METRIC_N];
  static Uint32 last;
  static int valid;
  Uint32 now=SDL_GetTicks();
  if (valid && now-last<1000u) { memcpy(out,cache,sizeof cache); return 1; }
  JNIEnv *env=SDL_AndroidGetJNIEnv();
  if (!env || (*env)->PushLocalFrame(env,8)<0) return 0;
  jobject act=SDL_AndroidGetActivity();
  jclass cls=act?(*env)->GetObjectClass(env,act):NULL;
  jmethodID mid=cls?(*env)->GetMethodID(env,cls,"playbackUiMemory","()[J"):NULL;
  jlongArray a=mid?(*env)->CallObjectMethod(env,act,mid):NULL;
  int ok=0;
  if (!(*env)->ExceptionCheck(env) && a && (*env)->GetArrayLength(env,a)==NV_UI_METRIC_N) {
    jlong data[NV_UI_METRIC_N];
    (*env)->GetLongArrayRegion(env,a,0,NV_UI_METRIC_N,data);
    if (!(*env)->ExceptionCheck(env)) {
      for (int i=0;i<NV_UI_METRIC_N;i++) out[i]=data[i];
      memcpy(cache,out,sizeof cache); last=now; valid=ok=1;
    }
  }
  if ((*env)->ExceptionCheck(env)) (*env)->ExceptionClear(env);
  (*env)->PopLocalFrame(env,NULL);
  return ok;
}
static inline void nv_ui_details(char out[NV_UI_DETAILS_N][NV_UI_DETAIL_LEN]) {
  memset(out,0,NV_UI_DETAILS_N*NV_UI_DETAIL_LEN);
  JNIEnv *env=SDL_AndroidGetJNIEnv();
  if (!env || (*env)->PushLocalFrame(env,8)<0) return;
  jobject act=SDL_AndroidGetActivity();
  jclass cls=act?(*env)->GetObjectClass(env,act):NULL;
  jmethodID mid=cls?(*env)->GetMethodID(env,cls,"playbackUiDetails","()[Ljava/lang/String;"):NULL;
  jobjectArray a=mid?(*env)->CallObjectMethod(env,act,mid):NULL;
  if (!(*env)->ExceptionCheck(env) && a && (*env)->GetArrayLength(env,a)==NV_UI_DETAILS_N) {
    for (int i=0;i<NV_UI_DETAILS_N;i++) {
      jstring s=(*env)->GetObjectArrayElement(env,a,i);
      if ((*env)->ExceptionCheck(env)) break;
      if (s) {
        const char *v=(*env)->GetStringUTFChars(env,s,NULL);
        if (v) { snprintf(out[i],NV_UI_DETAIL_LEN,"%s",v); (*env)->ReleaseStringUTFChars(env,s,v); }
        (*env)->DeleteLocalRef(env,s);
      }
    }
  }
  if ((*env)->ExceptionCheck(env)) (*env)->ExceptionClear(env);
  (*env)->PopLocalFrame(env,NULL);
}
#else
static inline int nv_ui_memory(int64_t out[NV_UI_METRIC_N]) { (void)out; return 0; }
static inline void nv_ui_details(char out[NV_UI_DETAILS_N][NV_UI_DETAIL_LEN]) {
  memset(out,0,NV_UI_DETAILS_N*NV_UI_DETAIL_LEN);
}
#endif
// NuvioTV standard heap tier: requested target + (connections+2) chunks.
// Display the warning limit, separately from the safe allocation budget.
// Auto displays a conservative upper estimate for the unknown stream bitrate.
// Returns 1 safe, 2 warning, -1 danger, 0 unavailable.
static inline int nv_ui_buffer_estimate(int64_t cap, int64_t maxChunk, int preset,
                                        int enabled, int count, int chunkMb,
                                        int *requestedMb, int *limitMb) {
  if (cap<=0 || maxChunk<=0) return 0;
  int64_t safe=cap/1048576, tier=maxChunk/1048576;
  if (safe<1 || tier<1) return 0;
  if (count<2) count=2;
  if (count>6) count=6;
  if (chunkMb<1) chunkMb=1;
  if (chunkMb>tier) chunkMb=(int)tier;
  int64_t overhead=enabled?(int64_t)(count+2)*chunkMb:0;
  int64_t automatic=safe-overhead, minimum=safe<25?safe:25;
  if (automatic<minimum) automatic=minimum;
  int64_t requested=(preset>0?preset:automatic)+overhead;
  int64_t warning=safe*5/4;
  *requestedMb=(int)requested;
  *limitMb=(int)warning;
  return requested>warning?-1:requested>safe?2:1;
}
#endif
