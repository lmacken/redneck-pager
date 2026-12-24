// pager_device.c - the Pager itself: panel, buttons, buzzer and motor
//
// What is known about the hardware comes from the Doom port (doom-pager,
// doomgeneric_linuxvt.c and i_pagersound.c), where it was measured:
//
//   - The panel is /dev/fb0, 222x480 RGB565 behind an SPI bus. A write only
//     reaches it when the kernel gets round to it, or at once with fsync,
//     which returns when the panel has the picture: about 40 ms for a whole
//     one, so 25 pictures a second at best. A thread does that while the
//     game works on the next.
//   - The buttons are ordinary input events: the D-pad's are the arrow keys',
//     red is BTN_SOUTH, green BTN_EAST, and there is KEY_POWER.
//   - The buzzer is an ALSA device that takes blocking writes; there is no
//     ALSA library on the Pager. A stream fades in over 30 ms when it starts.
//     Every sample is an interrupt, so the stream only runs when there is
//     something to hear.
//
//   --fpslog FILE     once a second: frames made and shown, and what they took
//   --nocap           do not wait for the panel (to measure the game alone)
//   --snddrive PCT    how hard sounds go into the clipper (default 300)
//   --fb, --input, --pcm, --vibrator PATH    other devices than the Pager's.
//                     --fb takes a file and --input a pipe: the tests run
//                     this backend that way
//
// Copyright (C) 2026 Luke Macken
// GNU General Public License version 2 or later; see GPL.TXT.

#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <pthread.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <time.h>
#include <unistd.h>
#include <linux/fb.h>
#include <linux/input.h>
#include <linux/kd.h>
#include <sound/asound.h>

#include "pager.h"
#include "pager_snd.h"

static const char *opt_fb = "/dev/fb0", *opt_input, *opt_fpslog;
static const char *opt_pcm = "/dev/snd/pcmC0D0p";
static const char *opt_vibrator = "/sys/class/gpio/vibrator/value";
static int opt_nocap;

int backend_args(int argc, char **argv)
{
	int i, n = 1;

	for (i = 1; i < argc; i++) {
		char *a = argv[i], *v = i + 1 < argc ? argv[i + 1] : NULL;

		if (strncmp(a, "--", 2)) { argv[n++] = a; continue; }
		if (!strcmp(a, "--nocap")) { opt_nocap = 1; continue; }
		if (!v) { fprintf(stderr, "redneck: no value for %s\n", a); exit(2); }
		i++;
		if (!strcmp(a, "--fb")) opt_fb = v;
		else if (!strcmp(a, "--input")) opt_input = v;
		else if (!strcmp(a, "--pcm")) opt_pcm = v;
		else if (!strcmp(a, "--vibrator")) opt_vibrator = v;
		else if (!strcmp(a, "--fpslog")) opt_fpslog = v;
		else if (!strcmp(a, "--snddrive")) pager_snd_drive = atoi(v);
		else { fprintf(stderr, "redneck: no such option: %s\n", a); exit(2); }
	}
	return n;
}

static int64_t now_ns(void)
{
	struct timespec ts;

	clock_gettime(CLOCK_MONOTONIC, &ts);
	return ts.tv_sec * 1000000000LL + ts.tv_nsec;
}

static void sleep_until(int64_t ns)
{
	struct timespec ts = { ns / 1000000000LL, ns % 1000000000LL };

	while (clock_nanosleep(CLOCK_MONOTONIC, TIMER_ABSTIME, &ts, NULL) == EINTR)
		;
}

uint64_t backend_usec(void)
{
	static int64_t start;
	int64_t now = now_ns();

	if (!start) start = now;
	return (now - start) / 1000;
}

// signals are for the main thread
static void no_signals(void)
{
	sigset_t all;

	sigfillset(&all);
	pthread_sigmask(SIG_BLOCK, &all, NULL);
}

// ---- the panel ---------------------------------------------------------------------

#define FRAME_BYTES (PANEL_W * PANEL_H * 2)

static int fb = -1, tty = -1;
static uint16_t frames[3][PANEL_W * PANEL_H] __attribute__((aligned(32)));
static uint16_t *drawing = frames[0], *pending, *spare[2] = { frames[1], frames[2] };
static int spares = 2;
static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t have = PTHREAD_COND_INITIALIZER, taken = PTHREAD_COND_INITIALIZER;
static int64_t push_start, push_time = 40000000;        // of the push under way; smoothed
static int64_t work_time = 25000000, work_start;        // of the game, for a frame
static int64_t work_most, push_most, init_time;        // for the log
static unsigned made, shown;
static FILE *fpslog;

static void *presenter(void *arg)
{
	uint16_t *f = NULL;
	int64_t start = 0;

	(void)arg;
	no_signals();
	for (;;) {
		pthread_mutex_lock(&lock);
		if (f) {
			spare[spares++] = f;
			int64_t took = now_ns() - start;
			push_time += (took - push_time) / 8;
			if (took > push_most) push_most = took;
			shown++;
		}
		while (!pending)
			pthread_cond_wait(&have, &lock);
		f = pending;
		pending = NULL;
		start = push_start = now_ns();
		pthread_cond_signal(&taken);
		pthread_mutex_unlock(&lock);

		if (pwrite(fb, f, FRAME_BYTES, 0) < 0 || fsync(fb) < 0)
			usleep(40000);
	}
	return NULL;
}

uint16_t *backend_frame(void) { return drawing; }

static void log_fps(void)
{
	static int64_t last;
	static unsigned last_made, last_shown, last_tics;
	int64_t now = now_ns();

	if (now - last < 1000000000LL) return;
	if (!last)
		fprintf(fpslog, "first picture after %.2f s\n", (now - init_time) / 1e9);
	else
		fprintf(fpslog, "made %.1f fps, shown %.1f fps, tics %.1f/s, work %.1f ms, push %.1f ms, "
			"at most %.1f and %.1f\n",
			(made - last_made) * 1e9 / (now - last), (shown - last_shown) * 1e9 / (now - last),
			(pager_tics - last_tics) * 1e9 / (now - last), work_time / 1e6, push_time / 1e6,
			work_most / 1e6, push_most / 1e6);
	fflush(fpslog);
	work_most = push_most = 0;
	last = now;
	last_made = made; last_shown = shown; last_tics = pager_tics;
}

void backend_present(void)
{
	int64_t slot = 0;

	pthread_mutex_lock(&lock);
	if (work_start) {
		int64_t took = now_ns() - work_start;
		work_time += (took - work_time) / 8;
		if (took > work_most) work_most = took;
	}
	if (pending) {          // not shown yet, and will not be: this one is newer
		uint16_t *stale = pending;
		pending = drawing;
		drawing = stale;
	} else {
		pending = drawing;
		drawing = spare[--spares];
	}
	made++;
	pthread_cond_signal(&have);
	if (!opt_nocap) {
		// wait until this frame is on its way, and then until there is just
		// time to make the next before the panel is free: it shows what the
		// buttons said last
		while (pending)
			pthread_cond_wait(&taken, &lock);
		slot = push_start + push_time - work_time - 4000000;
	}
	pthread_mutex_unlock(&lock);
	if (slot > now_ns())
		sleep_until(slot);
	work_start = now_ns();
	if (fpslog)
		log_fps();
}

// ---- the buttons -------------------------------------------------------------------

static struct { int fd, keyboard; } inputs[16];
static int ninputs;

#define HAS(bits, k) ((bits)[(k) / 8] >> ((k) % 8) & 1)

static void open_input(const char *path)
{
	unsigned char keys[KEY_MAX / 8 + 1] = { 0 };
	int fd = open(path, O_RDONLY | O_NONBLOCK | O_CLOEXEC);

	if (fd < 0) return;
	if (!opt_input) {
		if (ioctl(fd, EVIOCGBIT(EV_KEY, sizeof(keys)), keys) < 0 ||
		    !(HAS(keys, BTN_SOUTH) || HAS(keys, KEY_UP) || HAS(keys, KEY_A) || HAS(keys, KEY_POWER))) {
			close(fd);
			return;
		}
		ioctl(fd, EVIOCGRAB, 1);
	}
	inputs[ninputs].fd = fd;
	inputs[ninputs++].keyboard = HAS(keys, KEY_A) != 0;
}

static void open_inputs(void)
{
	char path[300];
	struct dirent *e;
	DIR *d;

	if (opt_input) {
		open_input(opt_input);
		return;
	}
	d = opendir("/dev/input");
	if (!d) return;
	while ((e = readdir(d)) && ninputs < 16)
		if (!strncmp(e->d_name, "event", 5)) {
			snprintf(path, sizeof(path), "/dev/input/%s", e->d_name);
			open_input(path);
		}
	closedir(d);
}

static int vib = -1;
static int64_t vib_until;

void backend_poll(void)
{
	static int64_t last;
	struct input_event ev[16];
	int64_t now = now_ns();
	int i, j, n;

	if (vib_until && now >= vib_until) {
		vib_until = 0;
		if (pwrite(vib, "0", 1, 0) < 0) { }
	}
	if (now - last < 2000000)       // the game asks far more often than fingers move
		return;
	last = now;
	for (i = 0; i < ninputs; i++)
		while ((n = read(inputs[i].fd, ev, sizeof(ev))) > 0)
			for (j = 0; j < n / (int)sizeof(ev[0]); j++) {
				if (ev[j].type != EV_KEY || ev[j].value > 1) continue;
				pager_event(inputs[i].keyboard, ev[j].code, ev[j].value,
					backend_usec() / 1000);
			}
}

void backend_tic(void) { }

void backend_vibrate(int ms)
{
	if (vib < 0) return;
	if (pwrite(vib, "1", 1, 0) == 1)
		vib_until = now_ns() + ms * 1000000LL;
}

// ---- the buzzer --------------------------------------------------------------------

#define PERIODS 4               // 32 ms of sound on its way at the most

static int pcm = -1;
static pthread_t snd_thread;
static volatile int snd_quit;

static struct snd_interval *interval(struct snd_pcm_hw_params *p, int n)
{
	return &p->intervals[n - SNDRV_PCM_HW_PARAM_FIRST_INTERVAL];
}

static void set_interval(struct snd_pcm_hw_params *p, int n, unsigned v)
{
	struct snd_interval *i = interval(p, n);

	i->min = i->max = v;
	i->openmin = i->openmax = 0;
	i->integer = 1;
}

static void set_mask(struct snd_pcm_hw_params *p, int n, unsigned bit)
{
	struct snd_mask *m = &p->masks[n - SNDRV_PCM_HW_PARAM_FIRST_MASK];

	memset(m->bits, 0, sizeof(m->bits));
	m->bits[bit >> 5] = 1u << (bit & 31);
}

// Without a buzzer the game is silent, but not without sounds: it waits for some
// of them to end, and would wait for ever if nothing played them.
int backend_snd_init(void)
{
	struct snd_pcm_hw_params p;
	struct snd_pcm_sw_params sw;
	int i;

	if (pcm >= 0) return 0;
	// Not blocking, for the open only: with something else playing on it the
	// kernel would keep the game waiting here until that is done.
	pcm = open(opt_pcm, O_WRONLY | O_NONBLOCK | O_CLOEXEC);
	if (pcm < 0) {                  // busy, or older firmware
		fprintf(stderr, "redneck: %s: %s (no sound)\n", opt_pcm, strerror(errno));
		return 0;
	}
	fcntl(pcm, F_SETFL, fcntl(pcm, F_GETFL) & ~O_NONBLOCK);

	memset(&p, 0, sizeof(p));
	for (i = 0; i <= SNDRV_PCM_HW_PARAM_LAST_MASK - SNDRV_PCM_HW_PARAM_FIRST_MASK; i++)
		memset(p.masks[i].bits, 0xff, sizeof(p.masks[i].bits));
	for (i = 0; i <= SNDRV_PCM_HW_PARAM_LAST_INTERVAL - SNDRV_PCM_HW_PARAM_FIRST_INTERVAL; i++)
		p.intervals[i].max = ~0u;
	p.rmask = ~0u;
	p.info = ~0u;
	set_mask(&p, SNDRV_PCM_HW_PARAM_ACCESS, SNDRV_PCM_ACCESS_RW_INTERLEAVED);
	set_mask(&p, SNDRV_PCM_HW_PARAM_FORMAT, SNDRV_PCM_FORMAT_S16_LE);
	set_interval(&p, SNDRV_PCM_HW_PARAM_CHANNELS, 1);
	set_interval(&p, SNDRV_PCM_HW_PARAM_RATE, SND_RATE);
	set_interval(&p, SNDRV_PCM_HW_PARAM_PERIOD_SIZE, SND_PERIOD);
	set_interval(&p, SNDRV_PCM_HW_PARAM_PERIODS, PERIODS);

	memset(&sw, 0, sizeof(sw));
	sw.tstamp_mode = SNDRV_PCM_TSTAMP_NONE;
	sw.period_step = 1;
	sw.avail_min = SND_PERIOD;
	sw.start_threshold = SND_PERIOD;
	sw.stop_threshold = sw.boundary = SND_PERIOD * PERIODS;
	while (sw.boundary * 2 <= 0x7fffffffUL - SND_PERIOD * PERIODS)
		sw.boundary *= 2;

	if (ioctl(pcm, SNDRV_PCM_IOCTL_HW_PARAMS, &p) < 0 ||
	    ioctl(pcm, SNDRV_PCM_IOCTL_SW_PARAMS, &sw) < 0) {
		fprintf(stderr, "redneck: %s: %s (no sound)\n", opt_pcm, strerror(errno));
		close(pcm);
		pcm = -1;
	}
	return 0;
}

static int snd_write(const int16_t *buf, unsigned n)
{
	while (n) {
		struct snd_xferi x = { 0, (void *)buf, n };

		if (ioctl(pcm, SNDRV_PCM_IOCTL_WRITEI_FRAMES, &x) < 0) {
			if (errno == EINTR) continue;
			// the game kept this thread waiting too long: start again
			if ((errno == EPIPE || errno == ESTRPIPE) &&
			    ioctl(pcm, SNDRV_PCM_IOCTL_PREPARE) == 0) continue;
			return -1;
		}
		buf += x.result;
		n -= x.result;
	}
	return 0;
}

static void *snd_main(void *arg)
{
	static const int16_t silence[SND_PERIOD * PERIODS];
	int16_t out[SND_PERIOD];
	int streaming = 0;
	int64_t next = now_ns();

	(void)arg;
	no_signals();
	while (!snd_quit) {
		if (!pager_snd_period(out) || pcm < 0) {
			if (streaming) {
				ioctl(pcm, SNDRV_PCM_IOCTL_DRAIN);
				streaming = 0;
				next = now_ns();
			}
			next += SND_PERIOD * 1000000000LL / SND_RATE;
			sleep_until(next);
			continue;
		}
		if (!streaming) {
			// the fade at the start is over silence, not over the sound
			if (ioctl(pcm, SNDRV_PCM_IOCTL_PREPARE) < 0 ||
			    snd_write(silence, SND_PERIOD * PERIODS) < 0) goto lost;
			streaming = 1;
		}
		if (snd_write(out, SND_PERIOD) < 0) goto lost;
		continue;
lost:
		fprintf(stderr, "redneck: %s: %s (no more sound)\n", opt_pcm, strerror(errno));
		close(pcm);
		pcm = -1;
		streaming = 0;
		next = now_ns();
	}
	if (pcm >= 0) ioctl(pcm, SNDRV_PCM_IOCTL_DROP);
	return NULL;
}

void backend_snd_start(void)
{
	snd_quit = 0;
	if (pthread_create(&snd_thread, NULL, snd_main, NULL))
		snd_thread = 0;
}

void backend_snd_stop(void)
{
	if (!snd_thread) return;
	snd_quit = 1;
	pthread_join(snd_thread, NULL);
	snd_thread = 0;
}

// ---- start and end -----------------------------------------------------------------

void backend_exit(void)
{
	// Called from a signal as well: only system calls.
	if (vib >= 0 && pwrite(vib, "0", 1, 0) < 0) { }
	if (tty >= 0) ioctl(tty, KDSETMODE, KD_TEXT);
}

static void killed(int sig)
{
	backend_exit();
	_exit(128 + sig);
}

void backend_init(void)
{
	static const int sigs[] = { SIGINT, SIGTERM, SIGHUP, SIGSEGV, SIGBUS, SIGILL, SIGFPE, SIGABRT };
	struct fb_var_screeninfo v;
	pthread_t t;
	unsigned i;

	init_time = now_ns();
	setvbuf(stdout, NULL, _IOLBF, 0);
	fb = open(opt_fb, O_RDWR | O_CLOEXEC);
	if (fb < 0) {
		fprintf(stderr, "redneck: %s: %s\n", opt_fb, strerror(errno));
		exit(1);
	}
	if (!strncmp(opt_fb, "/dev/", 5)) {
		if (ioctl(fb, FBIOGET_VSCREENINFO, &v) < 0 ||
		    v.xres != PANEL_W || v.yres != PANEL_H || v.bits_per_pixel != 16) {
			fprintf(stderr, "redneck: %s is not the Pager's panel\n", opt_fb);
			exit(1);
		}
		tty = open("/dev/tty0", O_RDWR | O_CLOEXEC);
		if (tty >= 0) ioctl(tty, KDSETMODE, KD_GRAPHICS);
	}
	open_inputs();
	if (!ninputs) {
		fprintf(stderr, "redneck: no buttons\n");
		backend_exit();
		exit(1);
	}
	vib = open(opt_vibrator, O_WRONLY | O_CLOEXEC);
	if (opt_fpslog) fpslog = fopen(opt_fpslog, "w");
	for (i = 0; i < sizeof(sigs) / sizeof(sigs[0]); i++)
		signal(sigs[i], killed);
	if (pthread_create(&t, NULL, presenter, NULL)) {
		fprintf(stderr, "redneck: no thread for the panel\n");
		backend_exit();
		exit(1);
	}
}
