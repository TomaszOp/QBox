// snd_esp32.c -- podlaczenie miksera Quake'a do DAC-a I2S

#include "quakedef.h"

#include "board.h"
#include "config.h"

#define RING_FRAMES	4096		// potega dwojki, wymaga tego snd_mix.c

qboolean SNDDMA_Init (void)
{
	int16_t	*ring;

	// S_Init() czyta shm->speed nawet wtedy, gdy zwrocimy blad,
	// wiec wskaznik trzeba ustawic zawsze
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

int SNDDMA_GetDMAPos (void)
{
	shm->samplepos = board_audio_pos () * 2;
	return shm->samplepos;
}

void SNDDMA_Submit (void)
{
}

void SNDDMA_Shutdown (void)
{
}
