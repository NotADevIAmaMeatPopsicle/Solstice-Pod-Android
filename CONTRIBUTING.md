# Contributing

Contributions to **Solstice-Pod-Android** are welcome. Please keep the following guidelines in mind when opening a pull request:

1. **Developer Certificate of Origin (DCO):** Every commit must include a `Signed-off-by:` trailer certifying that you have the right to submit the contribution under this repository's license (`git commit -s`). See [developercertificate.org](https://developercertificate.org/).
2. **Kernel testing & layout checks:** Test custom kernels and `.ko` modules via `fastboot boot` (RAM boot) and confirm `kernel/scripts/check-image-layout.py` (`< 0x2000000` ceiling) and `kernel/scripts/verify-packed-diagnostic.py` pass before flashing. See [docs/SAFETY.md](docs/SAFETY.md) for recovery details.
3. **No proprietary binaries or private data:** Do not commit `pod-backups/`, raw partition dumps, firmware blobs, APKs, device serial numbers, factory MAC addresses, personal LAN IPs, or Wi-Fi credentials.
4. **Hardware verification:** Only mark a subsystem "Working" after verifying it on physical `SP8096` hardware (including cold eMMC boot for persistent changes).
5. **Line endings:** Use LF (`\n`) for Linux scripts, patches, DTS, C/Python sources, YAML, and Markdown.
