/*
 * xgal.sndsrv.renkuos - sound server for RenkuOS (Haiku).
 *
 * xgalaga starts this program and writes one byte per sound request to its
 * standard input.  The byte is the sound number in the same order as the
 * sounds/ directory.  The raw files are unsigned 8 bit mono samples at
 * 8000 Hz, which is what the GameSound kit expects.
 */

#include <Application.h>
#include <GameSound.h>
#include <SimpleGameSound.h>
#include <OS.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define NUM_SOUNDS 8
#define NUM_VOICES 4

static const char *kSoundFiles[NUM_SOUNDS] = {
	"explode.raw",
	"firetorp.raw",
	"shield.raw",
	"torphit.raw",
	"explode_big.raw",
	"ddloo.raw",
	"warp.raw",
	"smart.raw"
};

static BSimpleGameSound *sSounds[NUM_SOUNDS][NUM_VOICES];
static unsigned char *sBuffers[NUM_SOUNDS];
static int32 sNextVoice[NUM_SOUNDS];
static const char *sDirectory = "sounds";

static unsigned char *
read_sound_file(const char *path, size_t *size)
{
	FILE *file = fopen(path, "rb");
	if (file == NULL)
		return NULL;

	fseek(file, 0, SEEK_END);
	long length = ftell(file);
	fseek(file, 0, SEEK_SET);
	if (length <= 0) {
		fclose(file);
		return NULL;
	}

	unsigned char *data = (unsigned char *)malloc((size_t)length);
	if (data == NULL) {
		fclose(file);
		return NULL;
	}
	if (fread(data, 1, (size_t)length, file) != (size_t)length) {
		free(data);
		fclose(file);
		return NULL;
	}
	fclose(file);
	*size = (size_t)length;
	return data;
}

static void
load_sounds(const char *directory)
{
	gs_audio_format format;
	memset(&format, 0, sizeof(format));
	format.frame_rate = 8000.0f;
	format.channel_count = 1;
	format.format = gs_audio_format::B_GS_U8;
	format.byte_order = 0;
	format.buffer_size = 0;

	for (int i = 0; i < NUM_SOUNDS; i++) {
		char path[1024];
		size_t size = 0;

		snprintf(path, sizeof(path), "%s/%s", directory, kSoundFiles[i]);
		sBuffers[i] = read_sound_file(path, &size);
		if (sBuffers[i] == NULL) {
			fprintf(stderr, "xgal.sndsrv: cannot read %s\n", path);
			continue;
		}

		/* Several voices, so that two explosions can sound together. */
		for (int v = 0; v < NUM_VOICES; v++) {
			BSimpleGameSound *sound = new BSimpleGameSound(sBuffers[i],
				size, &format);
			if (sound->InitCheck() != B_OK) {
				fprintf(stderr, "xgal.sndsrv: cannot create sound %s\n",
					path);
				delete sound;
				sound = NULL;
			} else
				sound->SetGain(0.6f);
			sSounds[i][v] = sound;
		}
	}
}

static int32
read_requests(void *)
{
	/* Let BApplication::Run() start before the GameSound kit is used. */
	snooze(300000);
	load_sounds(sDirectory);

	for (;;) {
		unsigned char request;
		ssize_t bytes = read(STDIN_FILENO, &request, 1);
		if (bytes <= 0)
			break;
		/* The game sends 0xff when it stops the sound server. */
		if (request == 0xff)
			break;
		if (request >= NUM_SOUNDS)
			continue;

		int voice = sNextVoice[request];
		sNextVoice[request] = (voice + 1) % NUM_VOICES;

		BSimpleGameSound *sound = sSounds[request][voice];
		if (sound == NULL)
			continue;
		if (sound->IsPlaying())
			sound->StopPlaying();
		sound->StartPlaying();
	}

	be_app->PostMessage(B_QUIT_REQUESTED);
	return 0;
}

int
main(int argc, char **argv)
{
	BApplication app("application/x-vnd.xgalaga-sndsrv");

	if (argc > 1)
		sDirectory = argv[1];

	thread_id reader = spawn_thread(read_requests, "xgalaga sound reader",
		B_NORMAL_PRIORITY, NULL);
	if (reader < B_OK || resume_thread(reader) != B_OK)
		return 1;

	app.Run();
	return 0;
}
