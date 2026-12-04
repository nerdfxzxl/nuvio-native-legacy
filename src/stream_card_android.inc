// SDL render thread only. Tiles bound GPU usage even for very tall filenames.
#include <jni.h>
#include "perftv.h"
enum { CARD_TILE_H = 256, CARD_TILE_COUNT = 36, CARD_UPLOADS_PER_FRAME = 2 };
static int cardUploadsThisFrame, cardMissesThisFrame;
typedef struct {
  GLuint texture;
  unsigned generation;
  int index, width, top, rows;
  uint64_t used;
} CardTile;
static CardTile cardTiles[CARD_TILE_COUNT];
static uint64_t cardTileUse, cardFrameFirstUse;

void stream_card_gl_clear(void) {
  for (int i = 0; i < CARD_TILE_COUNT; ++i) {
    GLuint texture = cardTiles[i].texture;
    if (texture) {
      gfx_tex_esquecer(texture);
      glDeleteTextures(1, &texture);
    }
  }
  memset(cardTiles, 0, sizeof cardTiles);
}

static int cardException(JNIEnv *env) {
  if (!(*env)->ExceptionCheck(env)) return 0;
  (*env)->ExceptionClear(env);
  return 1;
}

// All local references below belong to the caller's PushLocalFrame.
static jobject cardLayout(JNIEnv *env, int index, int width, int sendPayload) {
  jobject activity = SDL_AndroidGetActivity();
  if (!activity) return NULL;
  jclass cls = (*env)->GetObjectClass(env, activity);
  if (!cls) return NULL;
  jmethodID layout = (*env)->GetMethodID(env, cls, "layoutStreamCardAsync",
      "(III[B)Lspace/nuvio/nativelegacy/StreamCardParagraphs;");
  if (!layout) return NULL;
  jint generation = (jint)listaGeracao;
  jobject row = (*env)->CallObjectMethod(env, activity, layout, generation, index, width, NULL);
  if (cardException(env) || row || !sendPayload) return row;
  const StreamDisplay *source = &lista[index].display;
  char *json = stream_display_read(source);
  if (!json) return NULL;
  jbyteArray payload = (*env)->NewByteArray(env, (jsize)source->length);
  if (payload) (*env)->SetByteArrayRegion(env, payload, 0, (jsize)source->length, (const jbyte *)json);
  free(json);
  if (!payload || cardException(env)) return NULL;
  return (*env)->CallObjectMethod(env, activity, layout, generation, index, width, payload);
}

static int cardMeasure(int index, int width, int sendPayload) {
  JNIEnv *env = SDL_AndroidGetJNIEnv();
  if (!env || (*env)->PushLocalFrame(env, 12) < 0) { if (env) cardException(env); return 0; }
  jobject row = cardLayout(env, index, width, sendPayload);
  int height = 0;
  if (!cardException(env) && row) {
    jclass cls = (*env)->GetObjectClass(env, row);
    jmethodID method = cls ? (*env)->GetMethodID(env, cls, "getHeight", "()I") : NULL;
    if (method) height = (*env)->CallIntMethod(env, row, method);
  }
  if (cardException(env)) height = 0;
  (*env)->PopLocalFrame(env, NULL);
  return height;
}

// Pin resident tiles that will be visible anywhere in this frame, before
// earlier cards can evict them. Only tiles intersecting the viewport count.
static void cardPinVisible(int index, int width, float y) {
  for (int k=0;k<CARD_TILE_COUNT;k++) {
    CardTile *t=&cardTiles[k];
    if (t->texture && t->generation==listaGeracao && t->index==index &&
        t->width==width && y+t->top+t->rows>FOLHA_TOPO-8.0f &&
        y+t->top<folhaBase)
      t->used=++cardTileUse;
  }
}
static GLuint cardTile(int index, int width, int top, int rows, Uint32 *retryAt) {
  CardTile *slot = NULL;
  for (int i = 0; i < CARD_TILE_COUNT; ++i) {
    CardTile *t = &cardTiles[i];
    if (t->texture && t->generation == listaGeracao && t->index == index &&
        t->width == width && t->top == top && t->rows == rows) {
      t->used = ++cardTileUse;
      return t->texture;
    }
    // A collected texture cannot be overwritten before this frame finishes.
    if ((!t->texture || t->used<cardFrameFirstUse) && (!slot || t->used<slot->used)) slot=t;
  }
  if (!slot || cardUploadsThisFrame >= CARD_UPLOADS_PER_FRAME || cardMissesThisFrame >= 8) return 0;
  cardMissesThisFrame++;
  JNIEnv *env = SDL_AndroidGetJNIEnv();
  if (!env || (*env)->PushLocalFrame(env, 16) < 0) { if (env) cardException(env); return 0; }
  jobject row = cardLayout(env, index, width, 0);
  // Native height outlives the Java paragraph LRU. If a previously visited
  // card has lost both its texture and its paragraph, re-request its payload.
  // Pending/overflow retries stay bounded; no synchronous text shaping here.
  Uint32 now = SDL_GetTicks();
  if (!row && !cardException(env) &&
      (!*retryAt || SDL_TICKS_PASSED(now, *retryAt))) {
    *retryAt = now + 750u;
    row = cardLayout(env, index, width, 1);
  }
  GLuint result = 0;
  if (!cardException(env) && row) {
    jclass cls = (*env)->GetObjectClass(env, row);
    jmethodID method = cls ? (*env)->GetMethodID(env, cls, "tileAsync", "(II)[I") : NULL;
    jintArray rgba = method ? (*env)->CallObjectMethod(env, row, method, top, rows) : NULL;
    if (!cardException(env) && rgba && (*env)->GetArrayLength(env, rgba) == width * rows) {
      jint *pixels = (*env)->GetIntArrayElements(env, rgba, NULL);
      if (pixels) {
        GLuint texture = slot->texture;
        if (!texture) glGenTextures(1, &texture);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, texture);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        // Same-size replacements only change pixels; avoid reallocating GPU
        // storage on every LRU cache miss while scrolling long stream lists.
        if (slot->texture && slot->width == width && slot->rows == rows)
          glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, width, rows, GL_RGBA,
                          GL_UNSIGNED_BYTE, pixels);
        else
          glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, width, rows, 0, GL_RGBA,
                       GL_UNSIGNED_BYTE, pixels);
        (*env)->ReleaseIntArrayElements(env, rgba, pixels, JNI_ABORT);
        gfx_tex_esquecer(0);
        *slot = (CardTile){texture, listaGeracao, index, width, top, rows, ++cardTileUse};
        cardUploadsThisFrame++;
        if (perftv_enabled) perftv_uploads++;
        result = texture;
      }
    }
  }
  cardException(env);
  (*env)->PopLocalFrame(env, NULL);
  return result;
}

static int drawCardText(int index, int width, int height, Uint32 *retryAt,
                        float x, float y, float alpha) {
  int first = (int)fmaxf(0, FOLHA_TOPO - 8.0f - y) / CARD_TILE_H * CARD_TILE_H;
  GLuint ready[CARD_TILE_COUNT];
  int count = 0, any = 0;
  // Preserve ready text when a newly exposed tile is pending. Never blank an
  // already visible description just because another tile is still painting.
  for (int top = first; top < height && y + top < folhaBase; top += CARD_TILE_H) {
    if (count == CARD_TILE_COUNT) return 0;
    int rows = height - top < CARD_TILE_H ? height - top : CARD_TILE_H;
    ready[count] = cardTile(index, width, top, rows, retryAt);
    if (ready[count]) any = 1;
    count++;
  }
  if (!any) return 0;
  for (int i = 0; i < count; ++i) {
    int top = first + i * CARD_TILE_H;
    int rows = height - top < CARD_TILE_H ? height - top : CARD_TILE_H;
    if (!ready[i]) continue;
    gfx_tex_aspect_atual = 0;
    gfx_rect((GfxRect){x, y + top, width, rows}, ready[i], GFX_TEXTO, 0, 0, 0, 0, 1, 1, 1, alpha);
  }
  return 1;
}
