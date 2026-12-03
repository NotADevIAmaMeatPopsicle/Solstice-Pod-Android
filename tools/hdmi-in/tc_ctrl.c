#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/ioctl.h>

struct pod_cci_xfer {
    uint16_t reg;
    uint16_t len;
    uint8_t data[12];
};

#define POD_CCI_RESET _IO('P', 1)
#define POD_CCI_READ  _IOWR('P', 2, struct pod_cci_xfer)
#define POD_CCI_WRITE _IOW('P', 3, struct pod_cci_xfer)

static int cci_rd(int fd, uint16_t reg, uint8_t *buf, uint16_t len) {
    struct pod_cci_xfer x = { .reg = reg, .len = len };
    if (ioctl(fd, POD_CCI_READ, &x) < 0) { perror("POD_CCI_READ"); return -1; }
    memcpy(buf, x.data, len);
    return 0;
}

static int cci_wr(int fd, uint16_t reg, const uint8_t *buf, uint16_t len) {
    struct pod_cci_xfer x = { .reg = reg, .len = len };
    memcpy(x.data, buf, len);
    if (ioctl(fd, POD_CCI_WRITE, &x) < 0) { perror("POD_CCI_WRITE"); return -1; }
    return 0;
}

static int wr8(int fd, uint16_t reg, uint8_t v) { return cci_wr(fd, reg, &v, 1); }
static int wr16(int fd, uint16_t reg, uint16_t v) {
    uint8_t b[2] = { v & 0xff, (v >> 8) & 0xff };
    return cci_wr(fd, reg, b, 2);
}
static int wr32(int fd, uint16_t reg, uint32_t v) {
    uint8_t b[4] = { v & 0xff, (v >> 8) & 0xff, (v >> 16) & 0xff, (v >> 24) & 0xff };
    return cci_wr(fd, reg, b, 4);
}
static uint8_t rd8(int fd, uint16_t reg) { uint8_t v = 0; cci_rd(fd, reg, &v, 1); return v; }
static uint16_t rd16(int fd, uint16_t reg) { uint8_t b[2] = {0}; cci_rd(fd, reg, b, 2); return b[0] | (b[1] << 8); }

static void dump_status(int fd) {
    uint16_t id = rd16(fd, 0x0000);
    uint16_t ctl0 = rd16(fd, 0x0004);
    uint8_t sys = rd8(fd, 0x8520);
    uint8_t au0 = rd8(fd, 0x8523);
    uint8_t au1 = rd8(fd, 0x8524);
    uint8_t fs = rd8(fd, 0x8621) & 0x0f;
    uint16_t hact = (rd8(fd, 0x8582) | (rd8(fd, 0x8583) << 8)) & 0x1fff;
    uint16_t vact = (rd8(fd, 0x858c) | (rd8(fd, 0x858d) << 8)) & 0x1fff;
    printf("CHIPID=0x%04x CONFCTL0=0x%04x SYS_STATUS=0x%02x AU_STATUS0=0x%02x AU_STATUS1=0x%02x FS=0x%x Active=%ux%u\n",
           id, ctl0, sys, au0, au1, fs, hact, vact);
    printf("HPD_CTL=0x%02x DDC_CTL=0x%02x EDID_MODE=0x%02x EDID0=0x%02x%02x PHY_ENB=0x%02x PHY_RST=0x%02x DDCIO=0x%02x\n",
           rd8(fd, 0x8544), rd8(fd, 0x8543), rd8(fd, 0x85e0), rd8(fd, 0x8c00), rd8(fd, 0x8c01),
           rd8(fd, 0x8413), rd8(fd, 0x8414), rd8(fd, 0x84f4));
    printf("AU: 8600=%02x 8602=%02x 8608=%02x 8620=%02x 8621=%02x 8640=%02x 8652=%02x 8670=%02x NCO48=%02x%02x%02x%02x 850b=%02x 84f0=%02x\n",
           rd8(fd, 0x8600), rd8(fd, 0x8602), rd8(fd, 0x8608), rd8(fd, 0x8620), rd8(fd, 0x8621),
           rd8(fd, 0x8640), rd8(fd, 0x8652), rd8(fd, 0x8670),
           rd8(fd, 0x8674), rd8(fd, 0x8673), rd8(fd, 0x8672), rd8(fd, 0x8671),
           rd8(fd, 0x850b), rd8(fd, 0x84f0));
    printf("PKT: 8521=%02x 8522=%02x 8720(AIF)=%02x %02x %02x %02x %02x 8700(AVI)=%02x %02x %02x\n",
           rd8(fd, 0x8521), rd8(fd, 0x8522),
           rd8(fd, 0x8720), rd8(fd, 0x8721), rd8(fd, 0x8722), rd8(fd, 0x8723), rd8(fd, 0x8724),
           rd8(fd, 0x8700), rd8(fd, 0x8701), rd8(fd, 0x8702));
}

static int init_bridge(int fd, const char *edid_path) {
    uint8_t edid[256];
    int efd = open(edid_path, O_RDONLY);
    if (efd < 0) { perror("open edid"); return -1; }
    ssize_t elen = read(efd, edid, sizeof(edid));
    close(efd);
    if (elen != 128 && elen != 256) { fprintf(stderr, "Bad EDID len %zd\n", elen); return -1; }

    ioctl(fd, POD_CCI_RESET);
    /* Soft reset + wake */
    wr16(fd, 0x0002, 0x3f00);
    usleep(5000);
    wr16(fd, 0x0002, 0x0000);
    wr16(fd, 0x0004, 0x8004);

    /* HPD low while configuring */
    wr8(fd, 0x8544, 0x00);

    /* 48 MHz refclk: SYS_FREQ = 4800 (0x12c0), LOCK_REF_FREQ = 480000 (0x075300) */
    wr8(fd, 0x8540, 0xc0);
    wr8(fd, 0x8541, 0x12);
    wr8(fd, 0x8630, 0x00);
    wr8(fd, 0x8631, 0x53);
    wr8(fd, 0x8632, 0x07);
    /* FH_MIN=480 (0x01e0), FH_MAX=3168 (0x0c60), SCLK_CSC=4800 (0x12c0) */
    wr8(fd, 0x85ca, 0xe0);
    wr8(fd, 0x85cb, 0x01);
    wr8(fd, 0x85cc, 0x60);
    wr8(fd, 0x85cd, 0x0c);
    wr8(fd, 0x8a0c, 0xc0);
    wr8(fd, 0x8a0d, 0x12);
    /* NCO 48kHz & 44.1kHz for 48 MHz */
    wr8(fd, 0x8670, 0x02);
    wr32(fd, 0x8671, 0x020c49ba);
    wr32(fd, 0x8675, 0x01e1b089);

    /* PHY & Audio PLL & DDC IO (matching working Linux TC358840) */
    wr8(fd, 0x8410, 0x02);
    wr8(fd, 0x8411, 0x80);
    wr8(fd, 0x8412, 0x50);
    wr8(fd, 0x8414, 0xb2);
    usleep(1000);
    wr8(fd, 0x8414, 0xb3);
    wr8(fd, 0x8413, 0x3e);
    wr8(fd, 0x8413, 0x3f);
    wr8(fd, 0x84f0, 0x31); /* APLL ON */
    wr8(fd, 0x84f4, 0x01); /* DDC PWR ON */

    /* Audio config: unmute, 24-bit I2S, 2ch I2S output */
    wr8(fd, 0x8600, 0x00);
    wr8(fd, 0x8602, 0xf3);
    wr8(fd, 0x8603, 0x02);
    wr8(fd, 0x8604, 0x0c);
    wr8(fd, 0x8606, 0x05);
    wr8(fd, 0x8607, 0x00);
    wr8(fd, 0x8620, 0x22); /* FS_IMODE: MASK_NLPCM_SMODE | MASK_FS_SMODE */
    wr8(fd, 0x8640, 0x01); /* ACR_MODE: MASK_CTS_MODE */
    wr8(fd, 0x8641, 0x65);
    wr8(fd, 0x8642, 0x07);
    wr8(fd, 0x8652, 0x62); /* SDO_MODE1 = 24-bit I2S */
    wr8(fd, 0x8665, 0x10);

    /* Video output: YCbCr 422 8-bit UYVY (VOUT_FMT/FIL/SYNC0/CSC) */
    wr8(fd, 0x8a00, 0x01); /* VOUT_FMT: MASK_OUTFMT_422 | MASK_422FMT_NORMAL */
    wr8(fd, 0x8a01, 0x14); /* VOUT_FIL: MASK_422FIL_3_TAP_444 | MASK_444FIL_2_TAP */
    wr8(fd, 0x8a02, 0x02); /* VOUT_SYNC0: MASK_MODE_2 */
    wr8(fd, 0x8a08, 0x31); /* VOUT_CSC: BUILTIN | 601_YCBCR_LIMITED */
    wr8(fd, 0x8573, 0x01);
    wr8(fd, 0x8574, 0x08);
    wr8(fd, 0x8576, 0x02);
    wr8(fd, 0x8577, 0x01);

    /* Load EDID in internal RAM E-DDC mode (single-byte writes for CCI safety) */
    wr8(fd, 0x85e0, 0x02); /* EDID_MODE = RAM_EDDC */
    wr8(fd, 0x85e3, elen & 0xff);
    wr8(fd, 0x85e4, (elen >> 8) & 0xff);
    for (int i = 0; i < elen; i++) {
        if (wr8(fd, 0x8c00 + i, edid[i]) < 0) return -1;
    }

    /* Configure CSI-2 TX0 at 360 MHz DDR (PRD=3, FBD=59, FRS=0 -> 0x303b) */
    wr16(fd, 0x0004, 0x8cd4); /* VTX0EN off during CSI setup */
    wr16(fd, 0x0002, 0x0200); /* CTXRST */
    usleep(1000);
    wr16(fd, 0x0002, 0x0000);
    wr32(fd, 0x0108, 0x00000001); /* CSITX_CLKEN MUST be before PLLCONF */
    wr32(fd, 0x02ac, 0x0000303b); /* PLLCONF: PRD=3, FBD=59, FRS=0 */
    wr32(fd, 0x02a0, 0x00000001); /* MIPICLKEN enable */
    usleep(10000);
    wr32(fd, 0x02a0, 0x00000003); /* MIPICLKEN cken + enable */
    wr32(fd, 0x010c, 0x00000001); /* PPICLKEN */
    wr32(fd, 0x0118, 0x00000014); /* LANEEN: clk + 4 data lanes */
    wr32(fd, 0x0120, 0x00001388); /* LINEINITCNT = 5000 */
    wr32(fd, 0x0254, 0x00000005); /* LPTXTIMECNT */
    wr32(fd, 0x0258, 0x00230205); /* TCLK_HEADERCNT */
    wr32(fd, 0x025c, 0x000c0007); /* TCLK_TRAILCNT */
    wr32(fd, 0x0260, 0x00120006); /* THS_HEADERCNT */
    wr32(fd, 0x0264, 0x00005a00); /* TWAKEUP */
    wr32(fd, 0x0268, 0x0000000e); /* TCLK_POSTCNT */
    wr32(fd, 0x026c, 0x000c0008); /* THS_TRAILCNT */
    wr32(fd, 0x0270, 0x00000020); /* HSTXVREGCNT */
    wr32(fd, 0x0274, 0x0000001f); /* HSTXVREGEN */
    wr32(fd, 0x011c, 0x00000001); /* CSITX_START */

    /* Bypass splitter for <= 1920px width */
    wr16(fd, 0x5000, 0x0100); /* SPLITTX0_CTRL: MASK_SPBP */
    wr16(fd, 0x5080, 0x0100); /* SPLITTX1_CTRL: MASK_SPBP */
    wr16(fd, 0x500c, 0x0000); /* SPLITTX0_SPLIT */

    /* LP11 -> HS transition, unmute video, INIT_END, enable VTX0EN + ABUFEN */
    wr32(fd, 0x0150, 0x00000000); /* FUNCMODE: non-continuous (LP11) */
    usleep(1000);
    wr32(fd, 0x0150, 0x00000020); /* FUNCMODE: MASK_CONTCLKMODE (LP11->HS) */
    wr8(fd, 0x857f, 0xc0);        /* VI_MUTE: MASK_AUTO_MUTE (unmute) */
    wr8(fd, 0x854a, 0x01);        /* INIT_END: MASK_INIT_END */

    /* Enable I2S output + ABUFEN + VTX0EN (0x8cf5) and assert HPD */
    wr16(fd, 0x0004, 0x8cf5);
    wr16(fd, 0x0006, 0x0000);
    wr8(fd, 0x8543, 0x02); /* DDC5V 100ms */
    wr8(fd, 0x8544, 0x01); /* HPD HIGH (HPD_CTL0=0, HPD_OUT0=1) */
    printf("TC358840 initialized (%zdB EDID, 360MHz CSI0, I2S ABUFEN, HPD HIGH)\n", elen);
    return 0;
}

static void start_csi(int fd) {
    wr8(fd, 0x854a, 0x00); /* INIT_END = 0 */
    wr8(fd, 0x857f, 0xd0); /* VI_MUTE */
    wr16(fd, 0x0004, 0x8cd4);
    wr16(fd, 0x0002, 0x0200);
    usleep(1000);
    wr16(fd, 0x0002, 0x0000);
    wr32(fd, 0x0108, 0x00000001);
    wr32(fd, 0x02ac, 0x0000303b);
    wr32(fd, 0x02a0, 0x00000001);
    usleep(10000);
    wr32(fd, 0x02a0, 0x00000003);
    wr32(fd, 0x010c, 0x00000001);
    wr32(fd, 0x0118, 0x00000014);
    wr32(fd, 0x0120, 0x00001388);
    wr32(fd, 0x0254, 0x00000005);
    wr32(fd, 0x0258, 0x00230205);
    wr32(fd, 0x025c, 0x000c0007);
    wr32(fd, 0x0260, 0x00120006);
    wr32(fd, 0x0264, 0x00005a00);
    wr32(fd, 0x0268, 0x0000000e);
    wr32(fd, 0x026c, 0x000c0008);
    wr32(fd, 0x0270, 0x00000020);
    wr32(fd, 0x0274, 0x0000001f);
    wr32(fd, 0x011c, 0x00000001);
    wr16(fd, 0x5000, 0x0100);
    wr16(fd, 0x5080, 0x0100);
    wr16(fd, 0x500c, 0x0000);
    wr8(fd, 0x8a00, 0x01); /* VOUT_FMT: YCbCr 422 */
    wr8(fd, 0x8a01, 0x14); /* VOUT_FIL */
    wr8(fd, 0x8a02, 0x02); /* VOUT_SYNC0 */
    wr8(fd, 0x8a08, 0x31); /* VOUT_CSC */
    wr32(fd, 0x0150, 0x00000000);
    usleep(1000);
    wr32(fd, 0x0150, 0x00000020);
    wr8(fd, 0x857f, 0xc0);
    wr8(fd, 0x854a, 0x01);
    wr16(fd, 0x0004, 0x8cf5);
    wr16(fd, 0x0006, 0x0000);
    printf("TC358840 CSI-2 TX0 restarted after lock (360MHz, INIT_END=1, VI_MUTE=0xc0)\n");
}

int main(int argc, char **argv) {
    int fd = open("/dev/pod_hdmi_cci", O_RDWR);
    if (fd < 0) { perror("open /dev/pod_hdmi_cci"); return 1; }
    if (argc > 2 && strcmp(argv[1], "init") == 0) {
        if (init_bridge(fd, argv[2]) < 0) return 1;
        sleep(2);
    } else if (argc > 1 && strcmp(argv[1], "start") == 0) {
        start_csi(fd);
    } else if (argc > 1 && strcmp(argv[1], "fix_audio") == 0) {
        wr8(fd, 0x8608, 0x00);
        wr8(fd, 0x8620, 0x22); /* FS_IMODE: MASK_NLPCM_SMODE | MASK_FS_SMODE */
        wr8(fd, 0x8640, 0x01); /* ACR_MODE: MASK_CTS_MODE */
        wr8(fd, 0x8600, 0x00); /* FORCE_MUTE = 0 */
        printf("Fixed TC358840 FS_IMODE=0x22, ACR_MODE=0x01\n");
    }
    dump_status(fd);
    close(fd);
    return 0;
}
