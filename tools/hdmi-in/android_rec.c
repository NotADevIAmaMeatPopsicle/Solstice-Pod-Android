#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <math.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <sound/asound.h>

static void set_mask(struct snd_pcm_hw_params *p, int var, unsigned int bit) {
    struct snd_mask *m = &p->masks[var - SNDRV_PCM_HW_PARAM_FIRST_MASK];
    memset(m->bits, 0, sizeof(m->bits));
    m->bits[bit / 32] = 1U << (bit % 32);
}

static void set_int(struct snd_pcm_hw_params *p, int var, unsigned int min, unsigned int max) {
    struct snd_interval *i = &p->intervals[var - SNDRV_PCM_HW_PARAM_FIRST_INTERVAL];
    i->min = min; i->max = max; i->openmin = 0; i->openmax = 0; i->integer = 1; i->empty = 0;
}

int main(int argc, char **argv) {
    const char *dev = (argc > 1) ? argv[1] : "/dev/snd/pcmC0D0c";
    int secs = (argc > 2) ? atoi(argv[2]) : 3;
    int fd = open(dev, O_RDONLY);
    if (fd < 0) { perror("open"); return 1; }

    struct snd_pcm_hw_params p;
    memset(&p, 0, sizeof(p));
    for (int i = 0; i < SNDRV_PCM_HW_PARAM_LAST_MASK - SNDRV_PCM_HW_PARAM_FIRST_MASK + 1; i++)
        memset(p.masks[i].bits, 0xff, sizeof(p.masks[i].bits));
    for (int i = 0; i < SNDRV_PCM_HW_PARAM_LAST_INTERVAL - SNDRV_PCM_HW_PARAM_FIRST_INTERVAL + 1; i++) {
        p.intervals[i].min = 0; p.intervals[i].max = ~0U;
    }
    p.rmask = ~0U;
    set_mask(&p, SNDRV_PCM_HW_PARAM_ACCESS, SNDRV_PCM_ACCESS_RW_INTERLEAVED);
    set_mask(&p, SNDRV_PCM_HW_PARAM_FORMAT, SNDRV_PCM_FORMAT_S16_LE);
    set_mask(&p, SNDRV_PCM_HW_PARAM_SUBFORMAT, SNDRV_PCM_SUBFORMAT_STD);
    set_int(&p, SNDRV_PCM_HW_PARAM_CHANNELS, 2, 2);
    set_int(&p, SNDRV_PCM_HW_PARAM_RATE, 48000, 48000);
    set_int(&p, SNDRV_PCM_HW_PARAM_PERIOD_SIZE, 960, 960);
    set_int(&p, SNDRV_PCM_HW_PARAM_PERIODS, 4, 4);

    if (ioctl(fd, SNDRV_PCM_IOCTL_HW_PARAMS, &p) < 0) { perror("HW_PARAMS"); return 1; }
    struct snd_pcm_sw_params sw;
    memset(&sw, 0, sizeof(sw));
    sw.tstamp_mode = SNDRV_PCM_TSTAMP_NONE;
    sw.period_step = 1;
    sw.avail_min = 960;
    sw.start_threshold = 1;
    sw.stop_threshold = 960 * 4;
    if (ioctl(fd, SNDRV_PCM_IOCTL_SW_PARAMS, &sw) < 0) { perror("SW_PARAMS"); return 1; }
    if (ioctl(fd, SNDRV_PCM_IOCTL_PREPARE) < 0) { perror("PREPARE"); return 1; }

    int total = 48000 * secs;
    int16_t *buf = calloc(total * 2, sizeof(int16_t));
    int got = 0;
    while (got < total) {
        int chunk = (total - got > 960) ? 960 : (total - got);
        struct snd_xferi x = { .buf = buf + got * 2, .frames = chunk };
        if (ioctl(fd, SNDRV_PCM_IOCTL_READI_FRAMES, &x) < 0) { perror("READI"); break; }
        got += x.result;
    }
    close(fd);

    int l_pk = 0, r_pk = 0;
    double l_sq = 0, r_sq = 0;
    int l_zc = 0, r_zc = 0;
    for (int i = 0; i < got; i++) {
        int l = buf[i*2], r = buf[i*2 + 1];
        if (abs(l) > l_pk) l_pk = abs(l);
        if (abs(r) > r_pk) r_pk = abs(r);
        l_sq += (double)l * l;
        r_sq += (double)r * r;
        if (i > 0) {
            if (buf[(i-1)*2] <= 0 && l > 0) l_zc++;
            if (buf[(i-1)*2 + 1] <= 0 && r > 0) r_zc++;
        }
    }
    double dur = got / 48000.0;
    printf("Android captured %d frames: L_peak=%d L_rms=%.1f L_freq=%.1fHz | R_peak=%d R_rms=%.1f R_freq=%.1fHz\n",
           got, l_pk, got ? sqrt(l_sq/got) : 0.0, dur > 0 ? l_zc/dur : 0.0,
           r_pk, got ? sqrt(r_sq/got) : 0.0, dur > 0 ? r_zc/dur : 0.0);
    free(buf);
    return 0;
}
