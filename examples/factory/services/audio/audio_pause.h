/**
 * @file  audio_pause.h
 * @brief No sound from the watch for a while, and no player task with its 16 KB stack. The caller holds the speaker
 *        (watch_parts.h), so the web desktop's music has ended; short sounds, which claim nothing, are refused.
 *        Recordings go on. UI thread.
 */
#pragma once

/* false: the sound that plays now does not end within half a second; nothing is paused then. */
bool audio_pause(void);
/* Nothing that was stopped starts again by itself. */
void audio_resume(void);
