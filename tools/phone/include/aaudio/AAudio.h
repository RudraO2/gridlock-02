// The few calls of Android's AAudio.h the game uses, for tools/phone.
#pragma once
#include <stdint.h>
typedef int32_t aaudio_result_t, aaudio_format_t, aaudio_performance_mode_t, aaudio_data_callback_result_t;
struct AAudioStream;
struct AAudioStreamBuilder;
enum { AAUDIO_OK = 0, AAUDIO_FORMAT_PCM_FLOAT = 2, AAUDIO_PERFORMANCE_MODE_LOW_LATENCY = 12, AAUDIO_CALLBACK_RESULT_CONTINUE = 0, AAUDIO_ERROR_DISCONNECTED = -899 };
typedef aaudio_data_callback_result_t (*AAudioStream_dataCallback)(AAudioStream *, void *user, void *data, int32_t n);
typedef void (*AAudioStream_errorCallback)(AAudioStream *, void *user, aaudio_result_t);
extern "C" {
aaudio_result_t AAudio_createStreamBuilder(AAudioStreamBuilder **);
void AAudioStreamBuilder_setFormat(AAudioStreamBuilder *, aaudio_format_t);
void AAudioStreamBuilder_setChannelCount(AAudioStreamBuilder *, int32_t);
void AAudioStreamBuilder_setSampleRate(AAudioStreamBuilder *, int32_t);
void AAudioStreamBuilder_setPerformanceMode(AAudioStreamBuilder *, aaudio_performance_mode_t);
void AAudioStreamBuilder_setDataCallback(AAudioStreamBuilder *, AAudioStream_dataCallback, void *);
void AAudioStreamBuilder_setErrorCallback(AAudioStreamBuilder *, AAudioStream_errorCallback, void *);
aaudio_result_t AAudioStreamBuilder_openStream(AAudioStreamBuilder *, AAudioStream **);
aaudio_result_t AAudioStreamBuilder_delete(AAudioStreamBuilder *);
int32_t AAudioStream_getFramesPerBurst(AAudioStream *);
aaudio_result_t AAudioStream_setBufferSizeInFrames(AAudioStream *, int32_t);
aaudio_result_t AAudioStream_requestStart(AAudioStream *);
aaudio_result_t AAudioStream_requestPause(AAudioStream *);
aaudio_result_t AAudioStream_requestStop(AAudioStream *);
aaudio_result_t AAudioStream_close(AAudioStream *);
}
