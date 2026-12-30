/**
 * @file snd_esp32.c
 * @brief EN: Connects the Quake mixer to the I2S output (audio_i2s.c).
 *        PL: Łączy mikser Quake'a z wyjściem I2S (audio_i2s.c).
 */

#include "quakedef.h"

#include "board.h"
#include "config.h"

/** EN: Length of the ring buffer in frames. snd_mix.c needs a power of two.
 *  PL: Długość bufora pierścieniowego w ramkach. snd_mix.c wymaga potęgi dwójki. */
#define RING_FRAMES	4096

/**
 * @brief EN: Describes the sound buffer to the engine and starts playing it.
 *        PL: Opisuje silnikowi bufor dźwięku i uruchamia jego odtwarzanie.
 *
 * @return EN: true on success, false = the game runs without sound.
 *         PL: true, gdy się udało, false = gra działa bez dźwięku.
 */
qboolean SNDDMA_Init (void)
{
	int16_t	*ring;

	// EN: S_Init() reads shm->speed even when an error is returned, so the pointer must always be set.
	// PL: S_Init() czyta shm->speed nawet wtedy, gdy zwrócimy błąd, więc wskaźnik trzeba ustawić zawsze.
	shm = &sn;
	shm->splitbuffer = false;
	shm->channels = 2;
	shm->samplebits = 16;
	shm->speed = AUDIO_MIX_RATE;
	shm->samples = RING_FRAMES * 2;
	shm->submission_chunk = 1;
	shm->samplepos = 0;
	shm->soundalive = true;
	shm->gamealive = true;

	ring = board_alloc_psram (RING_FRAMES * 2 * sizeof(int16_t), "dzwiek");
	shm->buffer = (unsigned char *)ring;
	if (!ring)
		return false;

	return board_audio_start (ring, RING_FRAMES, AUDIO_MIX_RATE) != 0;
}

/**
 * @brief EN: Tells the mixer which place of the buffer is being played.
 *        PL: Podaje mikserowi, które miejsce bufora jest odtwarzane.
 *
 * @return EN: Position in samples: two for each frame.
 *         PL: Pozycja w próbkach: po dwie na ramkę.
 */
int SNDDMA_GetDMAPos (void)
{
	shm->samplepos = board_audio_pos () * 2;
	return shm->samplepos;
}

// EN: Required by the engine, nothing to do on this device.
// PL: Wymagana przez silnik, na tym urządzeniu nie ma nic do zrobienia.
void SNDDMA_Submit (void)
{
}

void SNDDMA_Shutdown (void)
{
}
