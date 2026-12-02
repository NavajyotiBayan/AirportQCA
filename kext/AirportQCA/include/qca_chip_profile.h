//
// qca_chip_profile.h
// AirportQCA - chip profile table and board-2.bin (API 2) selector
//
// Header-only and freestanding (no libc, no allocation) so it can be used from
// the kext. NOT YET WIRED INTO THE DRIVER: see docs/KILLER_1435_PORTING.md.
//
// Selection policy mirrors NOTNlCE/Ath10kMac scripts/prepare-firmware.py:
//   1. exact key: bus=pci,vendor=168c,device=003e,subsystem-vendor=VVVV,subsystem-device=DDDD
//   2. fallback : bus=pci,bmi-chip-id=0,bmi-board-id=1   (un-keyed API 2 default)
// The Killer 1435 reports subsystem 1a56:1435 or 1a56:143a and both have exact
// entries in linux-firmware's QCA6174/hw3.0/board-2.bin. The fallback covers
// boards whose subsystem ID has no entry.
//
#ifndef _QCA_CHIP_PROFILE_H_
#define _QCA_CHIP_PROFILE_H_

#include <stdint.h>
#include <stddef.h>

#define QCA_PCI_VENDOR            0x168C
#define QCA6174_DEVICE_ID         0x003E   /* Killer Wireless-AC 1435 */
#define QCA9377_DEVICE_ID         0x0042

#define QCA_BOARD2_MAGIC          "QCA-ATH10K-BOARD"   /* followed by NUL, padded to 4 */
#define QCA_BOARD2_IE_BOARD       0
#define QCA_BOARD2_IE_NAME        0
#define QCA_BOARD2_IE_DATA        1
#define QCA_BOARD_DATA_SZ_6174    8124   /* every entry in QCA6174 board-2.bin */

struct QCAChipProfile {
    uint16_t    deviceId;
    const char *name;
    const char *fwDir;          /* firmware/ath10k/<dir> */
    uint32_t    boardDataSize;
    bool        usesBoard2;     /* board-2.bin container instead of board.bin */
    uint32_t    targetCpuMHz;
    uint32_t    otpLoadAddr;    /* BMI patch load address; VERIFY on hardware */
};

/* otpLoadAddr: Linux ath10k uses patch_load_addr 0x1234 for QCA6174 hw3.x; confirm in logs. */
static const QCAChipProfile kQCAChipProfiles[] = {
    { QCA9377_DEVICE_ID, "QCA9377 hw1.0", "QCA9377/hw1.0", 8124, false, 176, 0x1234 },
    { QCA6174_DEVICE_ID, "QCA6174 hw3.2", "QCA6174/hw3.0", QCA_BOARD_DATA_SZ_6174, true, 176, 0x1234 },
};

static inline const QCAChipProfile *qcaFindChipProfile(uint16_t deviceId)
{
    for (size_t i = 0; i < sizeof(kQCAChipProfiles) / sizeof(kQCAChipProfiles[0]); i++)
        if (kQCAChipProfiles[i].deviceId == deviceId)
            return &kQCAChipProfiles[i];
    return NULL;
}

/* ---- board-2.bin parsing ------------------------------------------------ */

static inline uint32_t qcaLE32(const uint8_t *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static inline size_t qcaAppendStr(char *dst, size_t pos, size_t cap, const char *s)
{
    while (*s && pos + 1 < cap) dst[pos++] = *s++;
    dst[pos] = 0;
    return pos;
}

static inline size_t qcaAppendHex4(char *dst, size_t pos, size_t cap, uint16_t v)
{
    static const char hex[] = "0123456789abcdef";
    for (int shift = 12; shift >= 0 && pos + 1 < cap; shift -= 4)
        dst[pos++] = hex[(v >> shift) & 0xF];
    dst[pos] = 0;
    return pos;
}

/* Exact board name used by ath10k for a PCI device. Returns length. */
static inline size_t qcaBuildBoardName(char *dst, size_t cap, uint16_t vendor, uint16_t device,
                                       uint16_t subVendor, uint16_t subDevice)
{
    size_t p = 0;
    p = qcaAppendStr(dst, p, cap, "bus=pci,vendor=");
    p = qcaAppendHex4(dst, p, cap, vendor);
    p = qcaAppendStr(dst, p, cap, ",device=");
    p = qcaAppendHex4(dst, p, cap, device);
    p = qcaAppendStr(dst, p, cap, ",subsystem-vendor=");
    p = qcaAppendHex4(dst, p, cap, subVendor);
    p = qcaAppendStr(dst, p, cap, ",subsystem-device=");
    p = qcaAppendHex4(dst, p, cap, subDevice);
    return p;
}

static inline bool qcaNameEq(const uint8_t *a, size_t aLen, const char *b)
{
    size_t i = 0;
    for (; i < aLen; i++)
        if (b[i] == 0 || (uint8_t)b[i] != a[i]) return false;
    return b[i] == 0;
}

/* Looks up `name` in an API-2 board container. On success returns true and sets
 * *data / *dataLen to the board blob inside `blob` (no copy). */
static inline bool qcaBoard2Find(const uint8_t *blob, size_t blobLen, const char *name,
                                 const uint8_t **data, size_t *dataLen)
{
    const size_t magicLen = sizeof(QCA_BOARD2_MAGIC);           /* includes NUL */
    const size_t start = (magicLen + 3) & ~(size_t)3;
    if (!blob || blobLen < start) return false;
    for (size_t i = 0; i + 1 < magicLen; i++)
        if (blob[i] != (uint8_t)QCA_BOARD2_MAGIC[i]) return false;

    size_t off = start;
    while (off + 8 <= blobLen) {
        uint32_t id = qcaLE32(blob + off), len = qcaLE32(blob + off + 4);
        off += 8;
        if (len > blobLen - off) return false;
        if (id == QCA_BOARD2_IE_BOARD) {
            const uint8_t *nm = NULL; size_t nmLen = 0;
            const uint8_t *dt = NULL; size_t dtLen = 0;
            size_t so = off, end = off + len;
            while (so + 8 <= end) {
                uint32_t sid = qcaLE32(blob + so), slen = qcaLE32(blob + so + 4);
                so += 8;
                if (slen > end - so) break;
                if (sid == QCA_BOARD2_IE_NAME) { nm = blob + so; nmLen = slen; }
                else if (sid == QCA_BOARD2_IE_DATA) { dt = blob + so; dtLen = slen; }
                so += (slen + 3) & ~(size_t)3;
            }
            if (nm && dt && qcaNameEq(nm, nmLen, name)) {
                *data = dt; *dataLen = dtLen;
                return true;
            }
        }
        off += (len + 3) & ~(size_t)3;
    }
    return false;
}

/* Exact subsystem match first, then the generic PCI default. */
static inline bool qcaBoard2Select(const uint8_t *blob, size_t blobLen, uint16_t subVendor,
                                   uint16_t subDevice, const uint8_t **data, size_t *dataLen,
                                   bool *usedFallback)
{
    char name[96];
    qcaBuildBoardName(name, sizeof(name), QCA_PCI_VENDOR, QCA6174_DEVICE_ID, subVendor, subDevice);
    if (usedFallback) *usedFallback = false;
    if (qcaBoard2Find(blob, blobLen, name, data, dataLen)) return true;
    if (usedFallback) *usedFallback = true;
    return qcaBoard2Find(blob, blobLen, "bus=pci,bmi-chip-id=0,bmi-board-id=1", data, dataLen);
}

#endif /* _QCA_CHIP_PROFILE_H_ */
