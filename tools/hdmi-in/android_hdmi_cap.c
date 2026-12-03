#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <errno.h>
#include <fcntl.h>
#include <unistd.h>
#include <poll.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <linux/videodev2.h>
#include <linux/ion.h>
#include <linux/msm_ion.h>
#include <media/msm_camsensor_sdk.h>
#include <media/msm_cam_sensor.h>
#include <media/msmb_isp.h>
#include <media/msmb_ispif.h>

#define NUM_BUFS 4
#define WIDTH 1920
#define HEIGHT 1080
#define STRIDE (WIDTH * 2)
#define FRAME_SIZE (STRIDE * HEIGHT)

static int alloc_ion_buf(int ion_fd, size_t len, int *out_fd, void **out_ptr) {
    struct ion_allocation_data alloc = {
        .len = (len + 4095) & ~4095UL,
        .align = 4096,
        .heap_id_mask = ION_HEAP(ION_SYSTEM_HEAP_ID),
        .flags = 0,
    };
    if (ioctl(ion_fd, ION_IOC_ALLOC, &alloc) < 0) { perror("ION_IOC_ALLOC"); return -1; }
    struct ion_fd_data share = { .handle = alloc.handle };
    if (ioctl(ion_fd, ION_IOC_SHARE, &share) < 0) { perror("ION_IOC_SHARE"); return -1; }
    void *ptr = mmap(NULL, alloc.len, PROT_READ | PROT_WRITE, MAP_SHARED, share.fd, 0);
    if (ptr == MAP_FAILED) { perror("mmap ion"); close(share.fd); return -1; }
    memset(ptr, 0, len);
    *out_fd = share.fd;
    *out_ptr = ptr;
    return 0;
}

int main(int argc, char **argv) {
    setvbuf(stdout, NULL, _IONBF, 0);
    int use_tpg = (argc > 1 && strcmp(argv[1], "tpg") == 0);
    const char *out_path = (argc > 1 && !use_tpg) ? argv[1] : "/data/local/tmp/android_hdmi_frame.uyvy";

    int ion_fd = open("/dev/ion", O_RDONLY);
    int csiphy_fd = open("/dev/v4l-subdev0", O_RDWR);
    int csid_fd = open("/dev/v4l-subdev3", O_RDWR);
    int vfe_fd = open("/dev/v4l-subdev8", O_RDWR);
    int ispif_fd = open("/dev/v4l-subdev10", O_RDWR);
    if (ion_fd < 0 || csiphy_fd < 0 || csid_fd < 0 || vfe_fd < 0 || ispif_fd < 0) {
        perror("open device");
        return 1;
    }

    int buf_fds[NUM_BUFS];
    void *buf_ptrs[NUM_BUFS];
    for (int i = 0; i < NUM_BUFS; i++) {
        if (alloc_ion_buf(ion_fd, FRAME_SIZE, &buf_fds[i], &buf_ptrs[i]) < 0) return 1;
    }
    printf("Allocated %d ION buffers (%d bytes each)\n", NUM_BUFS, FRAME_SIZE);

    /* 1. CSIPHY0 init + cfg */
    struct csiphy_cfg_data phy_cfg = { .cfgtype = CSIPHY_INIT };
    if (ioctl(csiphy_fd, VIDIOC_MSM_CSIPHY_IO_CFG, &phy_cfg) < 0) { perror("CSIPHY_INIT"); return 1; }
    struct msm_camera_csiphy_params phy_p = {
        .lane_cnt = 4, .settle_cnt = 0x14, .lane_mask = 0x1f,
        .combo_mode = 0, .csid_core = 0, .csiphy_clk = 200000000,
        .csi_3phase = 0, .data_rate = 720000000ULL,
    };
    phy_cfg.cfgtype = CSIPHY_CFG;
    phy_cfg.cfg.csiphy_params = &phy_p;
    if (ioctl(csiphy_fd, VIDIOC_MSM_CSIPHY_IO_CFG, &phy_cfg) < 0) { perror("CSIPHY_CFG"); return 1; }

    /* 2. CSID0 init + optional TPG + cfg */
    struct csid_cfg_data csid_cfg = { .cfgtype = CSID_INIT };
    if (ioctl(csid_fd, VIDIOC_MSM_CSID_IO_CFG, &csid_cfg) < 0) { perror("CSID_INIT"); return 1; }
    if (use_tpg) {
        struct msm_camera_csid_testmode_parms tm = {
            .num_bytes_per_line = STRIDE, .num_lines = HEIGHT,
            .h_blanking_count = 0x100, .v_blanking_count = 0x20, .payload_mode = 0,
        };
        csid_cfg.cfgtype = CSID_TESTMODE_CFG;
        csid_cfg.cfg.csid_testmode_params = &tm;
        if (ioctl(csid_fd, VIDIOC_MSM_CSID_IO_CFG, &csid_cfg) < 0) { perror("CSID_TESTMODE_CFG"); return 1; }
    }
    struct msm_camera_csid_vc_cfg vc0 = { .cid = 0, .dt = 0x1e, .decode_format = 0x0f };
    struct msm_camera_csid_vc_cfg *vc_list[1] = { &vc0 };
    struct msm_camera_csid_params csid_p = {
        .lane_cnt = 4, .lane_assign = 0x4320, .phy_sel = 0, .csi_clk = 200000000,
        .lut_params = { .num_cid = 1, .vc_cfg_a = { vc0 }, .vc_cfg = { vc_list[0] } },
    };
    csid_cfg.cfgtype = CSID_CFG;
    csid_cfg.cfg.csid_params = &csid_p;
    if (ioctl(csid_fd, VIDIOC_MSM_CSID_IO_CFG, &csid_cfg) < 0) { perror("CSID_CFG"); return 1; }
    printf("CSIPHY0 + CSID0 (%s) configured\n", use_tpg ? "TPG" : "LIVE");

    /* 3. VFE0 SMMU attach + line-based RDI0 (frame_base=0 so WR_IMAGE_SIZE/WR_BUFFER_CFG are programmed!) */
    struct msm_vfe_smmu_attach_cmd smmu = {
        .security_mode = NON_SECURE_MODE,
        .iommu_attach_mode = IOMMU_ATTACH,
    };
    if (ioctl(vfe_fd, VIDIOC_MSM_ISP_SMMU_ATTACH, &smmu) < 0) { perror("ISP_SMMU_ATTACH"); }

    struct msm_vfe_input_cfg in_cfg;
    memset(&in_cfg, 0, sizeof(in_cfg));
    in_cfg.input_src = VFE_RAW_0;
    in_cfg.input_pix_clk = 148500000;
    in_cfg.d.rdi_cfg.cid = 0;
    in_cfg.d.rdi_cfg.frame_based = 1;
    if (ioctl(vfe_fd, VIDIOC_MSM_ISP_INPUT_CFG, &in_cfg) < 0) { perror("ISP_INPUT_CFG"); return 1; }

    uint32_t sid = ISP_NATIVE_BUF_BIT | 1;
    struct msm_isp_buf_request breq = {
        .session_id = 1, .stream_id = sid, .num_buf = NUM_BUFS, .buf_type = ISP_PRIVATE_BUF,
    };
    if (ioctl(vfe_fd, VIDIOC_MSM_ISP_REQUEST_BUF, &breq) < 0) { perror("ISP_REQUEST_BUF"); return 1; }

    for (int i = 0; i < NUM_BUFS; i++) {
        struct msm_isp_qbuf_info qb;
        memset(&qb, 0, sizeof(qb));
        qb.handle = breq.handle;
        qb.buf_idx = i;
        qb.buffer.num_planes = 1;
        qb.buffer.planes[0].addr = buf_fds[i];
        qb.buffer.planes[0].offset = 0;
        qb.buffer.planes[0].length = FRAME_SIZE;
        if (ioctl(vfe_fd, VIDIOC_MSM_ISP_ENQUEUE_BUF, &qb) < 0) { perror("ISP_ENQUEUE_BUF"); return 1; }
    }

    struct msm_vfe_axi_stream_request_cmd sreq;
    memset(&sreq, 0, sizeof(sreq));
    sreq.session_id = 1;
    sreq.stream_id = sid;
    sreq.output_format = V4L2_PIX_FMT_UYVY;
    sreq.stream_src = RDI_INTF_0;
    sreq.frame_base = 1;
    sreq.buf_divert = 0;
    sreq.plane_cfg[0].output_width = WIDTH;
    sreq.plane_cfg[0].output_height = HEIGHT;
    sreq.plane_cfg[0].output_stride = WIDTH; /* pixels, not bytes! */
    sreq.plane_cfg[0].output_scan_lines = HEIGHT;
    sreq.plane_cfg[0].output_plane_format = Y_PLANE;
    sreq.plane_cfg[0].csid_src = 0;
    sreq.plane_cfg[0].rdi_cid = 0;
    if (ioctl(vfe_fd, VIDIOC_MSM_ISP_REQUEST_STREAM, &sreq) < 0) { perror("ISP_REQUEST_STREAM"); return 1; }

    struct msm_vfe_axi_stream_update_cmd ucmd;
    memset(&ucmd, 0, sizeof(ucmd));
    ucmd.num_streams = 1;
    ucmd.update_type = UPDATE_STREAM_ADD_BUFQ;
    ucmd.update_info[0].stream_handle = sreq.axi_stream_handle;
    ucmd.update_info[0].user_stream_id = sid;
    if (ioctl(vfe_fd, VIDIOC_MSM_ISP_UPDATE_STREAM, &ucmd) < 0) { perror("UPDATE_STREAM_ADD_BUFQ"); }

    struct v4l2_event_subscription sub;
    memset(&sub, 0, sizeof(sub));
    sub.type = (1 << ISP_EVENT_MASK_INDEX_ERROR) |
               (1 << ISP_EVENT_MASK_INDEX_IOMMU_P_FAULT) |
               (1 << ISP_EVENT_MASK_INDEX_REG_UPDATE) |
               (1 << ISP_EVENT_MASK_INDEX_SOF) |
               (1 << ISP_EVENT_MASK_INDEX_BUF_DIVERT) |
               (1 << ISP_EVENT_MASK_INDEX_BUF_DONE) |
               (1 << ISP_EVENT_MASK_INDEX_REG_UPDATE_MISSING) |
               (1 << ISP_EVENT_MASK_INDEX_PING_PONG_MISMATCH) |
               (1 << ISP_EVENT_MASK_INDEX_BUF_FATAL_ERROR);
    if (ioctl(vfe_fd, VIDIOC_SUBSCRIBE_EVENT, &sub) < 0) perror("SUBSCRIBE_EVENT");

    struct msm_vfe_axi_stream_cfg_cmd scfg;
    memset(&scfg, 0, sizeof(scfg));
    scfg.num_streams = 1;
    scfg.stream_handle[0] = sreq.axi_stream_handle;
    scfg.cmd = START_STREAM;
    if (ioctl(vfe_fd, VIDIOC_MSM_ISP_CFG_STREAM, &scfg) < 0) { perror("ISP_CFG_STREAM START"); return 1; }
    printf("VFE0 RDI0 armed (buf=0x%x stream=0x%x)\n", breq.handle, sreq.axi_stream_handle);

    /* 4. ISPIF setup & start */
    struct ispif_cfg_data icfg;
    memset(&icfg, 0, sizeof(icfg));
    icfg.cfg_type = ISPIF_SET_VFE_INFO;
    icfg.vfe_info.num_vfe = 2;
    icfg.vfe_info.info[0].id = 0;
    icfg.vfe_info.info[0].ver = 0x70000000;
    icfg.vfe_info.info[1].id = 1;
    icfg.vfe_info.info[1].ver = 0x70000000;
    if (ioctl(ispif_fd, VIDIOC_MSM_ISPIF_CFG, &icfg) < 0) { perror("ISPIF_SET_VFE_INFO"); }

    memset(&icfg, 0, sizeof(icfg));
    icfg.cfg_type = ISPIF_INIT;
    icfg.csid_version = 0x30050000;
    if (ioctl(ispif_fd, VIDIOC_MSM_ISPIF_CFG, &icfg) < 0) { perror("ISPIF_INIT"); return 1; }

    memset(&icfg, 0, sizeof(icfg));
    icfg.cfg_type = ISPIF_CFG;
    icfg.params.num = 1;
    icfg.params.entries[0].vfe_intf = VFE0;
    icfg.params.entries[0].intftype = RDI0;
    icfg.params.entries[0].num_cids = 1;
    icfg.params.entries[0].cids[0] = CID0;
    icfg.params.entries[0].csid = CSID0;
    if (ioctl(ispif_fd, VIDIOC_MSM_ISPIF_CFG, &icfg) < 0) { perror("ISPIF_CFG"); return 1; }

    icfg.cfg_type = ISPIF_START_FRAME_BOUNDARY;
    if (ioctl(ispif_fd, VIDIOC_MSM_ISPIF_CFG, &icfg) < 0) { perror("ISPIF_START"); return 1; }
    enum msm_vfe_input_src ru_src = VFE_RAW_0;
    ioctl(vfe_fd, VIDIOC_MSM_ISP_REG_UPDATE_CMD, &ru_src);
    printf("ISPIF started! Polling VFE0...\n");

    int got_frame = -1;
    struct pollfd pfd = { .fd = vfe_fd, .events = POLLPRI };
    for (int tries = 0; tries < 40 && got_frame < 0; tries++) {
        int pr = poll(&pfd, 1, 500);
        if (pr <= 0) continue;
        struct v4l2_event ev;
        if (ioctl(vfe_fd, VIDIOC_DQEVENT, &ev) == 0) {
            struct msm_isp_event_data *ed = (struct msm_isp_event_data *)ev.u.data;
            printf("  EVENT type=0x%x frame_id=%u buf_idx=%d\n", ev.type, ed->frame_id, ed->u.buf_done.buf_idx);
            if ((ev.type & 0xFFFFFF00) == ISP_EVENT_SOF) {
                ioctl(vfe_fd, VIDIOC_MSM_ISP_REG_UPDATE_CMD, &ru_src);
            }
            if (ev.type == ISP_EVENT_BUF_DONE) got_frame = ed->u.buf_done.buf_idx;
        }
    }

    /* Clean teardown */
    icfg.cfg_type = ISPIF_STOP_IMMEDIATELY; ioctl(ispif_fd, VIDIOC_MSM_ISPIF_CFG, &icfg);
    icfg.cfg_type = ISPIF_RELEASE; ioctl(ispif_fd, VIDIOC_MSM_ISPIF_CFG, &icfg);
    scfg.cmd = STOP_IMMEDIATELY; ioctl(vfe_fd, VIDIOC_MSM_ISP_CFG_STREAM, &scfg);
    struct msm_vfe_axi_stream_release_cmd srel = { .stream_handle = sreq.axi_stream_handle };
    ioctl(vfe_fd, VIDIOC_MSM_ISP_RELEASE_STREAM, &srel);
    ioctl(vfe_fd, VIDIOC_MSM_ISP_RELEASE_BUF, &breq);
    struct msm_camera_csid_params rel_csid = {0};
    csid_cfg.cfgtype = CSID_RELEASE; csid_cfg.cfg.csid_params = &rel_csid;
    ioctl(csid_fd, VIDIOC_MSM_CSID_IO_CFG, &csid_cfg);
    struct msm_camera_csiphy_params rel_phy = { .lane_mask = 0x1f, .csid_core = 0 };
    phy_cfg.cfgtype = CSIPHY_RELEASE; phy_cfg.cfg.csiphy_params = &rel_phy;
    ioctl(csiphy_fd, VIDIOC_MSM_CSIPHY_IO_CFG, &phy_cfg);

    for (int i = 0; i < NUM_BUFS; i++) {
        uint8_t *p = (uint8_t *)buf_ptrs[i];
        size_t nz = 0;
        for (size_t j = 0; j < FRAME_SIZE; j++) if (p[j]) nz++;
        if (nz) printf("  buf[%d] has %zu non-zero bytes (first 8: %02x %02x %02x %02x %02x %02x %02x %02x)\n",
                       i, nz, p[0], p[1], p[2], p[3], p[4], p[5], p[6], p[7]);
    }
    if (got_frame >= 0 && got_frame < NUM_BUFS) {
        FILE *f = fopen(out_path, "wb");
        if (f) { fwrite(buf_ptrs[got_frame], 1, FRAME_SIZE, f); fclose(f); }
        printf("CAPTURED FRAME %d -> %s (%d bytes)\n", got_frame, out_path, FRAME_SIZE);
        return 0;
    }
    printf("No BUF_DONE received.\n");
    return 1;
}
