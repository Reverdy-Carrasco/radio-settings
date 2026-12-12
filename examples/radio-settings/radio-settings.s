/* Made for OS 1.7.3 of the OP-1 Field. The pack 'radio settings' (examples/radio-settings).
 *
 * One hook at 0x8c0e2a40: the two instructions that load the Silabs FM property number
 * FM_AGC_OVERRIDE (0x1502) into R0 and call set_property (at 0x8c0e1114) to write it. Those
 * are the last two instructions the stock init runs with the Si473x chip before the main loop
 * takes over. Our routine takes them over: it replays the stock write of FM_AGC_OVERRIDE, and
 * then writes seven more properties at the same spot in the init so they take effect at every
 * power-up of the chip.
 *
 * The seven new writes:
 *   FM_SEEK_TUNE_RSSI_THRESHOLD    (0x1404) = 8    (stock = 18; the seek finds more weak stations)
 *   FM_BLEND_RSSI_STEREO_THRESHOLD (0x1700) = 16   (Silabs default 49; blends stereo far earlier)
 *   FM_BLEND_RSSI_MONO_THRESHOLD   (0x1701) = 8    (Silabs default 30)
 *   FM_BLEND_SNR_STEREO_THRESHOLD  (0x1800) = 10   (Silabs default 27)
 *   FM_BLEND_SNR_MONO_THRESHOLD    (0x1801) = 5    (Silabs default 14)
 *   FM_BLEND_MULTIPATH_STEREO_THR  (0x1804) = 64
 *   FM_BLEND_MULTIPATH_MONO_THR    (0x1805) = 127
 *
 * The stock instruction at 0x8c0e2a48 (a 2-byte 0x6008) is not touched: after our RTS the
 * firmware's init runs on as if nothing had happened.
 *
 * Called by the loader's long call written over the eight bytes at 0x8c0e2a40. The firmware's
 * function set_property, at 0x8c0e1114, expects R0 = property number and R1 = value; it builds
 * the Silabs I2C buffer and sends it. Standard Blackfin+ call convention: twelve bytes of
 * argument space above RETS. P3 is a preserved register, so set_property returns with its value
 * intact: we keep set_property's address there for the eight calls.
 */
.text
.align 2

.global op1f_radio_init_hook
.type op1f_radio_init_hook, STT_FUNC
op1f_radio_init_hook:
    [--SP] = RETS;
    [--SP] = P3;                        /* preserved across calls: holds set_property's address */
    SP += -12;                          /* argument space for every call below */

    P3.H = 0x8c0e;                      /* set_property: R0 = property, R1 = value */
    P3.L = 0x1114;

    /* Replay the stock write: set_property(FM_AGC_OVERRIDE = 0x1502, 0x5501). */
    R0 = 0x1502 (Z);
    R1 = 0x5501 (Z);
    CALL (P3);

    /* FM_SEEK_TUNE_RSSI_THRESHOLD = 8 (the stock init writes 18 a few instructions earlier,
     * so this overrides it). */
    R0 = 0x1404 (Z);
    R1 = 0x0008 (Z);
    CALL (P3);

    /* FM_BLEND_RSSI_STEREO_THRESHOLD = 16 */
    R0 = 0x1700 (Z);
    R1 = 0x0010 (Z);
    CALL (P3);

    /* FM_BLEND_RSSI_MONO_THRESHOLD = 8 */
    R0 = 0x1701 (Z);
    R1 = 0x0008 (Z);
    CALL (P3);

    /* FM_BLEND_SNR_STEREO_THRESHOLD = 10 */
    R0 = 0x1800 (Z);
    R1 = 0x000a (Z);
    CALL (P3);

    /* FM_BLEND_SNR_MONO_THRESHOLD = 5 */
    R0 = 0x1801 (Z);
    R1 = 0x0005 (Z);
    CALL (P3);

    /* FM_BLEND_MULTIPATH_STEREO_THR = 64 */
    R0 = 0x1804 (Z);
    R1 = 0x0040 (Z);
    CALL (P3);

    /* FM_BLEND_MULTIPATH_MONO_THR = 127 */
    R0 = 0x1805 (Z);
    R1 = 0x007f (Z);
    CALL (P3);

    SP += 12;
    P3 = [SP++];
    RETS = [SP++];
    RTS;
.size op1f_radio_init_hook, .-op1f_radio_init_hook
