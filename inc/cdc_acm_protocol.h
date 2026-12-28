/*
 * cdc_acm_protocol.h
 * 
 * Greaseweazle protocol over CDC ACM streams.
 * 
 * Written & released by Keir Fraser <keir.xen@gmail.com>
 * 
 * This is free and unencumbered software released into the public domain.
 * See the file COPYING for more details, or visit <http://unlicense.org>.
 */


/*
 * GREASEWEAZLE COMMAND SET
 * 
 * NOTE: Commands cannot be pipelined. Do not issue a new command until the
 * previous command is completed with all expected bytes received by the host.
 */

/* CMD_GET_INFO, length=3, idx. Returns 32 bytes after ACK. */
#define CMD_GET_INFO        0
/* [BOOTLOADER] CMD_UPDATE, length=6, <update_len>. 
 * Host follows after a successful ACK response with <update_len> bytes.
 * Bootloader finally returns a status byte, 0 on success. */
/* [MAIN FIRMWARE] CMD_UPDATE, length=10, <update_len>, 0xdeafbee3.
 * Host follows after a successful ACK response with <update_len> bytes.
 * Main firmware finally returns a status byte, 0 on success. */
#define CMD_UPDATE          1
/* CMD_SEEK, length=3-4, cyl#. Seek to cyl# on selected drive.
 * cyl# is signed: length=3 => int8_t cyl#; length=4 => int16_t cyl# */
#define CMD_SEEK            2
/* CMD_HEAD, length=3, head# (0=bottom) */
#define CMD_HEAD            3
/* CMD_SET_PARAMS, length=3+nr, idx, <nr bytes> */
#define CMD_SET_PARAMS      4
/* CMD_GET_PARAMS, length=4, idx, nr_bytes. Returns nr_bytes after ACK. */
#define CMD_GET_PARAMS      5
/* CMD_MOTOR, length=4, drive#, on/off. Turn on/off a drive motor. */
#define CMD_MOTOR           6
/* CMD_READ_FLUX, length=8-12. Argument is gw_read_flux; optional fields
 * may be omitted. Returns flux readings terminating with EOStream (NUL). */
#define CMD_READ_FLUX       7
/* CMD_WRITE_FLUX, length=4-8. Argument is gw_write_flux.
 * Host follows the ACK with flux values terminating with EOStream (NUL).
 * Device finally returns a status byte, 0 on success.
 * No further commands should be issued until the status byte is received. */
#define CMD_WRITE_FLUX      8
/* CMD_GET_FLUX_STATUS, length=2. Last read/write status returned in ACK. */
#define CMD_GET_FLUX_STATUS 9
/* CMD_SWITCH_FW_MODE, length=3, <mode>. No response on success: The device 
 * resets into the requested mode, and the USB connection also resets. */
#define CMD_SWITCH_FW_MODE 11
/* CMD_SELECT, length=3, drive#. Select drive# as current unit. */
#define CMD_SELECT         12
/* CMD_DESELECT, length=2. Deselect current unit (if any). */
#define CMD_DESELECT       13
/* CMD_SET_BUS_TYPE, length=3, bus_type. Set the bus type. */
#define CMD_SET_BUS_TYPE   14
/* CMD_SET_PIN, length=4, pin#, level. */
#define CMD_SET_PIN        15
/* CMD_RESET, length=2. Reset all state to initial (power on) values. */
#define CMD_RESET          16
/* CMD_ERASE_FLUX, length=6. Argument is gw_erase_flux. 
 * Device returns a status byte when erasure is completed, 0 on success. 
 * No further commands should be issued until the status byte is received. */
#define CMD_ERASE_FLUX     17
/* CMD_SOURCE_BYTES, length=6. Argument is gw_sink_source_bytes. */
#define CMD_SOURCE_BYTES   18
/* CMD_SINK_BYTES, length=6. Argument is gw_sink_source_bytes. */
#define CMD_SINK_BYTES     19
/* CMD_GET_PIN, length=3, pin#. Successful ACK is followed by pin-level byte
 * (1=High, 0=Low). Unsupported pin returns ACK_BAD_PIN and no pin level. */
#define CMD_GET_PIN        20
/* CMD_TEST_MODE, length=10, 0x6e504b4e, 0x382910d3 
 * Responds ACK_OKAY and then switches to board test mode until reset. */
#define CMD_TEST_MODE      21
/* CMD_NOCLICK_STEP, length=2 
 * Steps outward from cylinder 0. This is expected to be ignored by the drive,
 * but will reset the Disk Change signal if a disk has been inserted. 
 * On successful return the drive is always at cylinder 0. */
#define CMD_NOCLICK_STEP   22
#define CMD_MAX            22

/*
 * LOGICAL MODE COMMANDS (fordp2002 fork; not in upstream Greaseweazle).
 * Protocol version 2. Numbered well above CMD_MAX, which is unchanged so
 * that stock host tools see this firmware exactly as upstream firmware.
 * Stock firmware answers these with ACK_BAD_COMMAND. Discover support, and
 * which encodings are implemented, with GETINFO_LOGICAL.
 * The encoding (LENC_*) is a parameter of every command. An encoding that
 * is defined but not implemented by this firmware is answered with
 * ACK_NOT_IMPLEMENTED, and nothing is done.
 */
/* CMD_READ_TRACK, length=12. Argument is gw_logical_req. Decodes sectors
 * on the current cylinder/head and, after the ACK, returns a
 * gw_logical_result reply block (see below). */
#define CMD_READ_TRACK     64
/* CMD_READ_SECTOR, length=12. Argument is gw_logical_req, nr_sectors=1.
 * As CMD_READ_TRACK, for the single sector first_sector. */
#define CMD_READ_SECTOR    65
/* CMD_WRITE_TRACK, length=14. Argument is gw_write_track. After the ACK
 * the host sends nr_sectors x gw_write_sector then nr_sectors x (128<<N)
 * data bytes. The track is then written from index to index, and a
 * gw_write_result reply block is returned. */
#define CMD_WRITE_TRACK    66
/* CMD_WRITE_SECTOR, length=12. Reserved: always ACK_NOT_IMPLEMENTED. */
#define CMD_WRITE_SECTOR   67

/*
 * PRESET COMMANDS (fordp2002 fork, docs/FORMAT_PRESETS.md). Each names a
 * disc format by preset number. Argument: gw_preset_req, length=11.
 * The FDC forms (RP2350 with the FDC engine) are always the logical
 * number + CMD_FDC_OFFSET; without the engine they are unknown commands.
 * Test-only numbers, if ever needed, are allocated from 255 downwards.
 */
/* CMD_FORMAT_TRACK: deferred, always ACK_NOT_IMPLEMENTED. */
#define CMD_FORMAT_TRACK   73
/* CMD_READ_SECTORS: count sectors from position first. After the ACK, a
 * gw_logical_result reply block as CMD_READ_TRACK's (missing sectors'
 * data: "MISSING SECTOR:" repeated). */
#define CMD_READ_SECTORS   74
/* CMD_WRITE_SECTORS: logical form, whole track only (first 0, count =
 * sectors per track). After the ACK the host sends the sector data in
 * logical order; the track is written from index to index, and a
 * gw_logical_result + count x gw_logical_sector reply (no data) follows. */
#define CMD_WRITE_SECTORS  75
/* CMD_GET_PRESET, CMD_FIND_PRESET: deferred, always ACK_NOT_IMPLEMENTED. */
#define CMD_GET_PRESET     76
#define CMD_FIND_PRESET    77
/* CMD_PROBE_DRIVE, length=6 or 7 (Greaseweazle Logical 2.10 and up).
 * Argument is gw_probe_req (its options byte may be left out). Selects the
 * unit, optionally steps out to track 0, and watches the index line; after
 * the ACK, returns a gw_probe_result reply block: 16 bytes, 20 with
 * PROBE_O_WHOLE, or 48 with PROBE_O_SETTLE (2.12). Without PROBE_O_WHOLE it never touches a motor. The
 * previous drive selection is restored. */
#define CMD_PROBE_DRIVE    78
/* CMD_DETECT_GOTEK, length=3, drive# (Greaseweazle Logical 2.06 and up).
 * Is the drive certainly a Gotek? Turns every motor off, and leaves them
 * off; never steps, starts a motor or writes. After the ACK, returns a
 * gw_gotek_result. The previous drive selection is restored. 79 is held
 * for user formats. */
#define CMD_DETECT_GOTEK   80
#define CMD_FDC_OFFSET      8
#define CMD_FORMAT_TRACK_FDC  (CMD_FORMAT_TRACK + CMD_FDC_OFFSET)  /* 81 */
#define CMD_READ_SECTORS_FDC  (CMD_READ_SECTORS + CMD_FDC_OFFSET)  /* 82 */
#define CMD_WRITE_SECTORS_FDC (CMD_WRITE_SECTORS + CMD_FDC_OFFSET) /* 83 */


/*
 * CMD_SET_BUS CODES
 */
#define BUS_NONE            0
#define BUS_IBMPC           1
#define BUS_SHUGART         2
/*#define BUS_APPLE2        3*/ /* reserved for Adafruit_Floppy */


/*
 * ACK RETURN CODES
 */
#define ACK_OKAY            0
#define ACK_BAD_COMMAND     1
#define ACK_NO_INDEX        2
#define ACK_NO_TRK0         3
#define ACK_FLUX_OVERFLOW   4
#define ACK_FLUX_UNDERFLOW  5
#define ACK_WRPROT          6
#define ACK_NO_UNIT         7
#define ACK_NO_BUS          8
#define ACK_BAD_UNIT        9
#define ACK_BAD_PIN        10
#define ACK_BAD_CYLINDER   11
#define ACK_OUT_OF_SRAM    12
#define ACK_OUT_OF_FLASH   13
/* Logical mode (fork): */
#define ACK_BAD_SIZE_CODE    14 /* sector size code N not supported */
#define ACK_BAD_LOGICAL_ARGS 15 /* bad arguments, or data too big */
#define ACK_NOT_IMPLEMENTED  16 /* encoding/command defined, not built */
#define ACK_BAD_RATE         17 /* data rate outside the encoding's range */
#define ACK_TRACK_TOO_LONG   18 /* write: index came before the last sector
                                 * (gw_write_result.status only) */
/* 19: retired (FDC test mode), not reused. 23-24: user formats. */
#define ACK_BAD_PRESET       20 /* unknown or retired preset */
#define ACK_PRESET_NO_TRACK  21 /* preset has no such cylinder/head */
#define ACK_BAD_SECTOR       22 /* reserved */
#define ACK_NOT_SUPPORTED    25 /* understood, not possible by design here */
#define ACK_VERIFY_FAIL      26 /* write/format with verify read back bad */
#define ACK_DISC_CHANGED     27 /* the disc stopped turning during a read or
                                 * write (taken out, perhaps changed): the
                                 * command stopped at once. From 2.11 */
#define ACK_DRIVE_BUSY       28 /* another bus (USB, RS232 or the host
                                 * computer's) has the board: free again
                                 * 10 s after it has finished
                                 * (docs/BUS_SHARING.md). Greaseweazle Next
                                 * images with RS232 only */


/*
 * CONTROL-CHANNEL COMMAND SET:
 * We abuse SET_LINE_CODING requests over endpoint 0, stashing a command
 * in the baud-rate field.
 */
#define BAUD_NORMAL        9600
#define BAUD_CLEAR_COMMS  10000


/*
 * Flux stream opcodes. Preceded by 0xFF byte.
 * 
 * Argument types:
 *  N28: 28-bit non-negative integer N, encoded as 4 bytes b0,b1,b2,b3:
 *   b0 = (uint8_t)(1 | (N <<  1))
 *   b1 = (uint8_t)(1 | (N >>  6))
 *   b2 = (uint8_t)(1 | (N >> 13))
 *   b3 = (uint8_t)(1 | (N >> 20))
 */
/* FLUXOP_INDEX [CMD_READ_FLUX]
 *  Args:
 *   +4 [N28]: ticks to index, relative to sample cursor.
 *  Signals an index pulse in the read stream. Sample cursor is unaffected. */
#define FLUXOP_INDEX      1
/* FLUXOP_SPACE [CMD_READ_FLUX, CMD_WRITE_FLUX]
 *  Args:
 *   +4 [N28]: ticks to increment the sample cursor.
 *  Increments the sample cursor with no intervening flux transitions. */
#define FLUXOP_SPACE      2
/* FLUXOP_ASTABLE [CMD_WRITE_FLUX]
 *  Args:
 *   +4 [N28]: astable period.
 *  Generate regular flux transitions at specified astable period. 
 *  Duration is specified by immediately preceding FLUXOP_SPACE opcode(s). */
#define FLUXOP_ASTABLE    3


/*
 * COMMAND PACKETS
 */

/* CMD_GET_INFO, index 0 */
#define GETINFO_FIRMWARE 0
struct packed gw_info {
    uint8_t fw_major;
    uint8_t fw_minor;
    uint8_t is_main_firmware; /* == 0 -> update bootloader */
    uint8_t max_cmd;
    uint32_t sample_freq;
    uint8_t hw_model, hw_submodel;
    uint8_t usb_speed;
    uint8_t mcu_id;
    uint16_t mcu_mhz;
    uint16_t mcu_sram_kb;
    uint16_t usb_buf_kb;
    /* Fork (Greaseweazle Logical) identification. Upstream's fields end
     * at byte 18; stock firmware sends the rest of the 32-byte reply as
     * zeros, and stock host tools read only the first 18. Filled in when
     * the reply is made. */
    uint8_t _fork_rsvd[2];   /* 0 */
    uint8_t fork_tag[2];     /* bytes 20-21: "GL"; 0, 0 = stock (or the
                              * bootloader) */
    uint8_t fork_major, fork_minor; /* as GETINFO_LOGICAL's */
    uint32_t fork_features;  /* GW_FEAT_* */
};                           /* 28 bytes, zero-padded to 32 */
extern struct gw_info gw_info;
#define GW_FORK_TAG0 'G'
#define GW_FORK_TAG1 'L'
#define GW_FEAT_LOGICAL     (1u<<0) /* logical mode, protocol 2 (64-67) */
#define GW_FEAT_PRESETS     (1u<<1) /* preset commands (74, 75) */
#define GW_FEAT_FDC         (1u<<2) /* FDC engine running (82, 83) */
#define GW_FEAT_PROBE_DRIVE (1u<<3) /* Probe Drive (78), from 2.10 */
#define GW_FEAT_DETECT_GOTEK (1u<<4) /* Detect Gotek (80), from 2.06 */
#define GW_FEAT_PRECOMP     (1u<<5) /* MFM write precomp, PARAMS_LOGICAL, 2.09 */
#define GW_FEAT_SETTLE      (1u<<6) /* write settle: PROBE_O_SETTLE and
                                     * write_settle_ms, from 2.12 */

/* CMD_GET_INFO, index 1 */
#define GETINFO_BW_STATS 1
struct packed gw_bw_stats {
    struct packed {
        uint32_t bytes;
        uint32_t usecs;
    } min_bw, max_bw;
};

#define GETINFO_CURRENT_DRIVE 7
#define GETINFO_DRIVE(unit)   (8+(unit))
struct packed gw_drive_info {
#define _GW_DF_cyl_valid 0
#define _GW_DF_motor_on  1
#define _GW_DF_is_flippy 2
    uint32_t flags;
    int32_t cyl;
};

/* CMD_READ_FLUX */
struct packed gw_read_flux {
    /** MANDATORY FIELDS: **/
    /* Maximum ticks to read for (or 0, for no limit). */
    uint32_t ticks;
    /* Maximum index pulses to read (or 0, for no limit). */
    uint16_t max_index;
    /** OPTIONAL FIELDS: **/
    /* Linger time, in ticks, to continue reading after @max_index pulses. */
    uint32_t max_index_linger; /* default: 500 microseconds */
};

/* CMD_WRITE_FLUX */
struct packed gw_write_flux {
    /* If non-zero, start the write at the index pulse. */
    uint8_t cue_at_index;
    /* If non-zero, terminate the write at the next index pulse. */
    uint8_t terminate_at_index;
    /** OPTIONAL FIELDS: **/
    /* Hard sector time, in ticks. Used to find first sector and to trigger
     * cue_at_index and terminate_at_index, if they are enabled. */
    uint32_t hard_sector_ticks; /* default: 0 (disabled) */
};

/* CMD_ERASE_FLUX */
struct packed gw_erase_flux {
    uint32_t ticks;
};

/* CMD_SINK_SOURCE_BYTES */
struct packed gw_sink_source_bytes {
    uint32_t nr_bytes;
    uint32_t seed;
};

/* CMD_{GET,SET}_PARAMS, index 0x40 (Greaseweazle Logical 2.03 and up):
 * session settings of this fork, cleared by CMD_RESET.
 * min_cyl: lowest cylinder CMD_SEEK accepts, -16 to 0 (default 0). Below 0
 * is for emulators (e.g. FlashFloppy's da-negative-steps) that keep count
 * of steps taken past track 0. Never use it with a real drive: its head
 * stops at track 0, so the firmware would lose track of the head. While
 * set, seek initialisation (as for flippy drives) steps inwards from
 * track 0 until TRK0 is released, so it finds cylinder 1 even if the
 * emulator was left below track 0.
 * mfm_precomp_ns (2.09 and up): MFM write precompensation of logical
 * Write Track and Write Sectors, 0 to 255 ns (0 = none; default
 * LOGICAL_PRECOMP_NS). A pulse with a 2-cell interval before it and 3 or
 * more after goes early by this much; 3 or more before and 2 after, late.
 * The rule and the 125 ns default are those of gw's --precomp and the PC's
 * 82077. FM writes are never precompensated.
 * write_settle_ms (2.12 and up): no logical or FDC write starts until this
 * long after the head last moved, 0 to 255 ms (default
 * LOGICAL_WRITE_SETTLE_MS). A real drive's spindle speed swings for a
 * while after a seek, and a write made then records the swing. A drive
 * measured by Probe Drive (PROBE_O_SETTLE), or found to be a Gotek by its
 * whole check, has its own value, which this default doesn't override;
 * sending write_settle_ms clears those, so the host's value then holds for
 * every drive. Stock flux writes are unchanged.
 * CMD_SET_PARAMS may send fewer bytes than the struct: the rest keep their
 * values, so a host that sends only min_cyl leaves precomp at the default. */
#define PARAMS_LOGICAL 0x40
#define LOGICAL_PRECOMP_NS 125
#define LOGICAL_WRITE_SETTLE_MS 100
struct packed gw_params_logical {
    int8_t min_cyl;
    uint8_t mfm_precomp_ns;
    uint8_t write_settle_ms;
};

/* CMD_{GET,SET}_PARAMS, index 0x41 (Greaseweazle Next images with RS232):
 * the RS232 link's rate in baud, 32 bits. SET_PARAMS is answered at the old
 * rate; the board changes once the answer has gone. 1200 up, no top limit
 * (above 250 kbit/s the MAX3232 is beyond its specification). Over USB it
 * is accepted and changes nothing. A BREAK on RS232 puts the rate back to
 * 9600 and drops any half-finished command. */
#define PARAMS_SERIAL 0x41
#define SERIAL_BAUD_MIN   1200
#define SERIAL_BAUD_RESET 9600

/* CMD_{GET,SET}_PARAMS, index 0x42 (the Greaseweazle Next's image with a host
 * bus, -bbcfdc; the others answer ACK_BAD_COMMAND): what the board's edge
 * connector is plugged into. It is kept in flash, and read at power-up only.
 * GET_PARAMS returns struct gw_params_host. SET_PARAMS sends 2 bytes: the
 * setting, and 1 to restart the board when the answer has gone (USB goes
 * away and comes back) or 0 not to. A 3rd, which may be left out, is the
 * options; without it they stay as they are. ACK_OUT_OF_FLASH: it couldn't be written.
 * SET_PARAMS needs the board, so it can be answered ACK_DRIVE_BUSY.
 * The numbers are those of hardware/next-fdc/host_select/host_select.h. */
#define PARAMS_HOST 0x42
struct packed gw_params_host {
    uint8_t setting;       /* HOST_*: for the next power-up */
    uint8_t in_use;        /* HOST_*: since the last one */
    uint8_t state;         /* HOST_IN_RESET and so on */
    uint8_t code;          /* the Next's, from its last reset. 255: none */
    uint8_t options;       /* bit 0 (HOST_DOUBLE_STEP): two steps for each of
                            * the host's tracks, for discs of 40 (or a
                            * 1541's 35) in drives of 80. These are for the
                            * next power-up, */
    uint8_t options_in_use; /* and these since the last one */
};

/* CMD_{GET,SET}_PARAMS, index 0 */
#define PARAMS_DELAYS 0
struct packed gw_delay {
    uint16_t select_delay; /* (usec) delay after asserting a drive select */
    uint16_t step_delay;   /* (usec) delay after a head-step pulse */
    uint16_t seek_settle;  /* (msec) delay after completing a seek operation */
    uint16_t motor_delay;  /* (msec) delay after turning on a drive spindle */
    uint16_t watchdog;     /* (msec) timeout after last command */
    uint16_t pre_write;    /* (usec) min time since previous head change */
    uint16_t post_write;   /* (usec) min time to next write/step/head-change */
    uint16_t index_mask;   /* (usec) post-trigger index mask */
};

/* CMD_GET_INFO, index 64 (fork): logical mode capabilities. */
#define GETINFO_LOGICAL 64
struct packed gw_logical_info {
    uint8_t api_version;   /* 2 */
    uint8_t max_sectors;   /* largest nr_sectors accepted (256-byte sectors) */
    uint8_t max_size_code; /* largest N accepted (128 << N bytes) */
    uint8_t cache_sectors; /* sector cache capacity (0 = no cache) */
    uint8_t fork_major;    /* firmware version: 2.00 and up */
    uint8_t fork_minor;
    uint8_t upstream_major; /* upstream Greaseweazle version it is based on */
    uint8_t upstream_minor;
    uint32_t buf_bytes;    /* largest reply / write data, in bytes */
    uint32_t read_encodings;   /* bit n: Read Track/Sector implements LENC n */
    uint32_t write_encodings;  /* bit n: Write Track implements LENC n */
    uint32_t write_sector_encodings; /* bit n: Write Sector (none yet) */
    uint16_t nr_presets;   /* preset commands: entries in the preset
                            * table (0: no preset commands) */
};                         /* 26 bytes, zero-padded to 32 */

/* CMD_GET_INFO, index 66 (fork): who has the drive. Only the Master rig's
 * image (-bbcfdc) knows it: the others answer ACK_BAD_COMMAND. Index 65 is the
 * FDC engine's (fdc_job.h). Any bus may ask at any time, and asking doesn't
 * count as using the drive. */
#define GETINFO_HOSTBUS 66
struct packed gw_hostbus_chip {
    uint8_t state;         /* HBS_*: how its last request is going */
    uint8_t op;            /* HBOP_*: what that was */
    uint8_t drive;         /* the host computer's number for it, + HBP_*:
                            * where that is. 255: none */
    uint8_t side;
    uint8_t cylinder;      /* where the controller has its head */
    uint8_t sector;        /* reads and writes: the first one's number */
    uint8_t result;        /* HBS_DONE: as the chip's own result (8271) or
                            * status (1770) has it. 0 is good. &04 after a
                            * 1770's seek: track 0 came too soon */
};
struct packed gw_hostbus_info {
    uint8_t api_version;   /* 1 */
    uint8_t owner;         /* HBO_*: who has the drive */
    uint8_t asker;         /* HBO_*: who this reply goes to */
    uint8_t flags;         /* HBF_* */
    uint32_t idle_ms;      /* how long the owner hasn't used it. 0 if it is */
    uint32_t free_in_ms;   /* when another may have it, if the owner does
                            * nothing more. 0: now */
    uint16_t handovers;    /* since power-on, as the next two. They wrap. */
    uint16_t resets;       /* of the host computer */
    uint16_t overruns;     /* accesses to the bus that core 1 has missed: at
                            * least so many. More than 0 is a fault */
    struct gw_hostbus_chip chip_8271, chip_1770;
};                         /* 32 bytes */
#define HBO_USB     0
#define HBO_RS232   1
#define HBO_8271    2
#define HBO_1770    3
#define HBO_1541    4
#define HBO_NOBODY  5 /* the first to ask has it at once */
#define HBF_IN_USE     (1u<<0) /* by its owner: a command, a drive selected or
                                * a motor on. Another has to wait 10 minutes */
#define HBF_8271_WANTS (1u<<1) /* the drive, or is using it */
#define HBF_1770_WANTS (1u<<2)
#define HBF_1541       (1u<<3) /* the board is a 1541 for a Commodore, and
                                * chip_8271 is about that: result is the
                                * 1541's error number, such as 74 */
#define HBF_1541_WANTS (1u<<4)
#define HBF_TOO_FAST   (1u<<5) /* FAULT: the drive last used turns at 360 rpm.
                                * It isn't one for these discs, and the
                                * computer is told that it isn't ready */
#define HBS_NONE       0 /* nothing yet. A 1770 whose motor waits for index
                          * pulses hasn't asked either */
#define HBS_WAITING    1 /* for the drive, or for a disc that turns */
#define HBS_UNDER_WAY  2
#define HBS_DONE       3
#define HBS_CALLED_OFF 4 /* by the computer, or its reset */
#define HBP_UNKNOWN 0x00 /* it hasn't been looked for yet */
#define HBP_DS0     0x10 /* Shugart drive 0, */
#define HBP_DS1     0x20 /* 1 (or a PC's drive B) */
#define HBP_DS2     0x30 /* or 2 */
#define HBP_PC_A    0x40 /* a PC's drive A, beyond the twist in the cable */
#define HBOP_SEEK       0
#define HBOP_READ       1
#define HBOP_WRITE      2
#define HBOP_READ_ID    3
#define HBOP_FORMAT     4 /* 1770: write track */
#define HBOP_VERIFY     5
#define HBOP_READ_TRACK 6

/* Encodings: the encoding parameter of every logical command. */
#define LENC_FM         0 /* IBM 3740 FM, single density (Acorn DFS) */
#define LENC_MFM        1 /* IBM System/34 MFM, double density (Acorn
                           * ADFS, PC, CP/M, ...) */
#define LENC_AMIGA      2 /* Amiga MFM (whole-track odd/even) */
#define LENC_APPLE2_62  3 /* Apple II GCR 6-and-2 (DOS 3.3, ProDOS); built
                           * from 2.15: see docs/LOGICAL_MODE.md */
#define LENC_APPLE2_53  4 /* Apple II GCR 5-and-3 (DOS 3.1, 3.2); built
                           * from 2.15 */
#define LENC_MAC_GCR    5 /* Apple 400K/800K GCR (Macintosh, IIgs) */
#define LENC_C64_GCR    6 /* Commodore 4-to-5 GCR (1541, 1571, 2031); built
                           * from 2.14: see docs/LOGICAL_MODE.md */
#define LENC_M2FM       7 /* Intel / HP M2FM */
#define LENC_VICTOR_GCR 8 /* Victor 9000 / Sirius 1 GCR */
#define LENC_MAX        8 /* higher values: ACK_BAD_LOGICAL_ARGS */

/* CMD_READ_TRACK, CMD_READ_SECTOR, CMD_WRITE_SECTOR (fork) */
struct packed gw_logical_req {
    uint8_t encoding;     /* LENC_* */
    uint8_t flags;        /* LFLAG_* */
    uint16_t rate_kbps;   /* data rate (kbit/s); 0: the encoding's default
                           * (FM 125, MFM 250, C64 GCR the 1541's zone for
                           * cyl_id, Apple II 255) */
    uint8_t cyl_id;       /* expected C in ID fields (logical track; C64
                           * GCR: the track number, from 1; Apple II: the
                           * track number, from 0) */
    uint8_t head_id;      /* expected H in ID fields (0 for Acorn DFS; not
                           * checked for C64 or Apple II GCR) */
    uint8_t first_sector; /* first R wanted (sector read: the R wanted) */
    uint8_t nr_sectors;   /* sectors wanted (sector read: must be 1) */
    uint8_t size_code;    /* N: 128 << N bytes per sector */
    uint8_t max_revs;     /* give up after this many revolutions (0 -> 3) */
};                        /* 10 bytes */
#define LFLAG_ANY_CYL  (1u<<0) /* do not check C */
#define LFLAG_ANY_HEAD (1u<<1) /* do not check H */
#define LFLAG_NO_CACHE (1u<<2) /* ignore cached sectors: read from disc */

/* CMD_PROBE_DRIVE (fork, 2.10) */
struct packed gw_probe_req {
    uint8_t unit;         /* drive to probe, as CMD_SELECT */
    uint8_t max_steps;    /* step out up to this many times until TRK0 is
                           * seen (0: don't move the head) */
    uint16_t max_ms;      /* watch the index for up to this long
                           * (0 -> 500, at most 2000) */
    uint8_t options;      /* PROBE_O_*; may be left out (length 6): 0 */
};                        /* 5 bytes */
#define PROBE_O_WHOLE (1u<<0) /* the whole check of one drive: see below */
#define PROBE_O_SETTLE (1u<<1) /* 2.12, with PROBE_O_WHOLE: measure the
                                * write settle time (see below) */
#define PROBE_SETTLE_WINDOWS 20
#define PROBE_SETTLE_TRIALS  6
#define PROBE_SETTLE_LIMIT_PPM 2500
struct packed gw_probe_result {   /* 16, 20 (WHOLE) or 48 (SETTLE) bytes */
    uint8_t status;       /* ACK_OKAY */
    uint8_t flags;        /* PROBE_F_* */
    uint8_t nr_index;     /* index pulses seen while watching (max 255) */
    uint8_t steps;        /* steps taken towards track 0 */
    uint32_t index_us;    /* time between the last two pulses (0: < 2) */
    uint32_t first_index_us; /* watch start to the first pulse (0: none) */
    uint32_t elapsed_us;  /* command start to finish */
    /* With PROBE_O_WHOLE only: */
    uint8_t drive;        /* PROBE_DRIVE_* */
    uint8_t gotek_doubts; /* GOTEK_D_*, if Detect Gotek's checks ran */
    uint16_t _rsvd;       /* 0 */
    /* With PROBE_O_SETTLE only (all 0 unless PROBE_F_SETTLE): */
    uint16_t settle_ms;   /* from the end of a seek until the speed stays
                           * within PROBE_SETTLE_LIMIT_PPM */
    uint16_t worst_ppm;   /* largest swing seen, in any window */
    int8_t swing[PROBE_SETTLE_WINDOWS]; /* worst swing in each 10 ms window
                           * from the end of a seek, in 0.05% steps (500 ppm),
                           * signed: + is slow (long cells) */
    uint8_t trials;       /* seeks measured, of PROBE_SETTLE_TRIALS */
    uint8_t _rsvd2[3];    /* 0 */
};
#define PROBE_RESULT_SHORT 16  /* bytes sent without PROBE_O_WHOLE */
#define PROBE_RESULT_WHOLE 20  /* with PROBE_O_WHOLE alone */
/* PROBE_O_WHOLE: every motor off (and left off), select, step out to
 * track 0 (max_steps, at least 1), watch the index with the motors off.
 * No TRK0 and no index: PROBE_DRIVE_NONE. Index with the motors off:
 * Detect Gotek's checks decide GOTEK or REAL (a drive that turns by
 * itself). Otherwise the unit's motor is turned on (with the usual motor
 * delay), the index watched again (PROBE_F_MOTOR), and the motor turned
 * off: PROBE_DRIVE_REAL, with or without a disc (nr_index). */
#define PROBE_DRIVE_NONE   0
#define PROBE_DRIVE_REAL   1
#define PROBE_DRIVE_GOTEK  2
#define PROBE_F_TRK0        (1u<<0) /* TRK0 asserted at the end */
#define PROBE_F_WRPROT      (1u<<1) /* WRPROT asserted at the end */
#define PROBE_F_RECAL_OK    (1u<<2) /* max_steps != 0, and TRK0 was found */
#define PROBE_F_PIN34_VALID (1u<<3) /* this board can read pin 34 */
#define PROBE_F_PIN34       (1u<<4) /* pin 34 asserted (READY or DSKCHG) */
#define PROBE_F_MOTOR       (1u<<5) /* PROBE_O_WHOLE: watched with the motor on */
#define PROBE_F_SETTLE      (1u<<6) /* PROBE_O_SETTLE: measured (flux found) */
/* PROBE_O_SETTLE: after the whole check finds a real drive turning with its
 * motor on, with the head at track 0: for each trial, step in N cylinders,
 * wait 200 ms, step back to track 0 and time the flux there for one
 * revolution plus 200 ms (N = 1, 1, 10, 10, 35, 35). The speed in each 10 ms
 * window is the flux intervals' length per unit of a grid (half the mean
 * shortest interval), so any encoding and rate will do, against the same
 * stretch of track one revolution later (the swing is over by then). A
 * Gotek, or a drive with no disc or no flux at track 0, isn't measured.
 * The unit's own write settle time is then set from settle_ms, as if by
 * write_settle_ms for that unit alone. From 2.12 any whole check that finds
 * a Gotek sets the unit's own write settle time to 0. */

/* CMD_DETECT_GOTEK (fork, 2.06) */
struct packed gw_gotek_result {   /* 20 bytes */
    uint8_t status;       /* ACK_OKAY */
    uint8_t is_gotek;     /* 1: certainly a Gotek. 0: treat as a real drive */
    uint8_t doubts;       /* GOTEK_D_*: why not (0 if is_gotek) */
    uint8_t nr_index;     /* index pulses seen with the motors off */
    uint32_t rev_us;      /* last revolution (0: fewer than 2 pulses) */
    uint32_t rev_spread_ns; /* longest revolution less the shortest */
    uint32_t pulses;      /* flux intervals measured */
    uint16_t pulse_error_ns; /* their mean distance from a whole us */
    uint16_t _rsvd;       /* 0 */
};
#define GOTEK_D_NO_INDEX   (1u<<0) /* no index, or it stopped */
#define GOTEK_D_UNSTEADY   (1u<<1) /* revolutions differ, as a motor's do */
#define GOTEK_D_FEW_PULSES (1u<<2) /* too little flux to judge by */
#define GOTEK_D_RAGGED     (1u<<3) /* flux off the grid, as a real disc's */

/* Sector cache: every good sector decoded by a Read Track/Sector command
 * is kept (up to gw_logical_info.cache_sectors, in the part of the USB
 * buffer not needed for the reply). A later read of the same track is
 * answered from the cache where possible; the disc is read only for
 * sectors not cached. The cache is discarded by any other command (seek,
 * head, select, motor, flux read/write, Write Track, ...), by a change of
 * encoding or size code, by a watchdog reset, and 2 seconds after it was
 * last filled. */

/* Reply to CMD_READ_TRACK / CMD_READ_SECTOR, sent after a successful ACK:
 *   gw_logical_result
 *   nr_sectors x gw_logical_sector     (in R order: first_sector upwards)
 *   nr_sectors x (128<<N) bytes   (in R order; zeroes if nothing read) */
struct packed gw_logical_result {
    uint8_t status;       /* ACK_OKAY, ACK_NO_INDEX or ACK_FLUX_OVERFLOW */
    uint8_t nr_sectors;
    uint8_t nr_good;      /* entries with LSEC_OK or LSEC_DELETED */
    uint8_t nr_cached;    /* of which served from the sector cache */
    uint8_t revs_used;    /* index pulses seen (0 if none: cached, or read in under a revolution) */
    uint8_t last_c;       /* C and H of the last good ID field seen on */
    uint8_t last_h;       /* the track, wanted or not (diagnostic) */
    uint8_t encoding;     /* LENC_* of the request */
    uint32_t index_us;    /* last index-to-index time (0 if unknown) */
    uint32_t elapsed_us;  /* command start to finish */
    uint16_t cell_ns;     /* final PLL raw cell period (0 if not read) */
    uint16_t _rsvd1;
};                        /* 20 bytes */
struct packed gw_logical_sector {
    uint8_t status;       /* LSEC_* */
    uint8_t c, h, r, n;   /* ID field as read (r always set) */
    uint8_t attempts;     /* data fields decoded for this sector by this
                           * command (0 if served from the cache) */
    uint16_t data_crc;    /* data CRC as recorded on disc. LENC_C64_GCR:
                           * the header's disk ID instead, its two bytes
                           * (little-endian) in the BAM's order. Apple II:
                           * the address field's volume */
};                        /* 8 bytes */
#define LSEC_OK         0
#define LSEC_NOT_FOUND  1 /* no matching ID field seen */
#define LSEC_ID_CRC     2 /* matching ID field seen, always bad CRC */
#define LSEC_NO_DATA    3 /* good ID field seen, no data field followed */
#define LSEC_DATA_CRC   4 /* data field always had a bad CRC (data sent) */
#define LSEC_DELETED    5 /* good data under a deleted data mark */
#define LSEC_VERIFY_FAIL 6 /* preset writes: read back bad */
#define LSEC_NOT_WRITTEN 7 /* preset writes: not written */

/* CMD_FORMAT_TRACK .. CMD_WRITE_SECTORS, and their FDC forms. */
struct packed gw_preset_req {
    uint16_t preset;      /* preset number (tools/presets/registry.txt) */
    uint8_t cyl;          /* logical cylinder: C in the IDs, rule lookup */
    uint8_t head;         /* logical head */
    uint8_t first;        /* position of the first sector: 0 = the track's
                           * first sector, whatever its ID */
    uint8_t count;        /* sectors, 1 .. sectors per track - first */
    uint8_t flags;        /* PFLAG_* */
    uint8_t max_revs;     /* 0 -> 3, max 10. Logical Write Sectors of a
                           * C64 GCR preset: the disk ID's first byte (BAM
                           * byte A2); of an Apple II preset: the volume */
    uint8_t fill;         /* Format Track with PFLAG_FILL. Logical Write
                           * Sectors of a C64 GCR preset: the disk ID's
                           * second byte (BAM byte A3) */
};                        /* 9 bytes */
#define PFLAG_ANY_CYL  (1u<<0) /* reads: do not check C */
#define PFLAG_ANY_HEAD (1u<<1) /* reads: do not check H */
#define PFLAG_NO_CACHE (1u<<2) /* logical reads: ignore the cache */
#define PFLAG_DELETED  (1u<<4) /* writes: deleted data marks */
#define PFLAG_VERIFY   (1u<<5) /* writes: read back and compare */
#define PFLAG_FILL     (1u<<6) /* format: fill every sector */

/* CMD_WRITE_TRACK (fork). The whole track is written in one revolution,
 * from index pulse to index pulse:
 *   gap4a x gap_byte
 *   [WFLAG_IAM: sync, index address mark, gap1 x gap_byte]
 *   for each sector, in the order sent:
 *     sync, ID address mark, C H R N, CRC, gap2 x gap_byte,
 *     sync, data (or deleted data) mark, 128<<N data bytes, CRC,
 *     gap3 x gap_byte
 *   gap_byte until the index pulse.
 * Sync is 6 x 0x00 (FM) or 12 x 0x00 (MFM; marks are preceded by 3 x A1,
 * or 3 x C2 for the IAM, with missing clocks). Sectors are written in the
 * order they are sent, so the host chooses interleave and skew.
 * Apple II GCR (docs/LOGICAL_MODE.md) lays gap4a x FF, then for each
 * sector gap3 self-syncs, FF, the address field, gap2 self-syncs and the
 * data field, then FF to the index; gap_byte is not used. */
struct packed gw_write_track {
    uint8_t encoding;     /* LENC_* */
    uint8_t flags;        /* WFLAG_* */
    uint16_t rate_kbps;   /* 0: the encoding's default */
    uint8_t nr_sectors;
    uint8_t size_code;    /* N: data bytes per sector = 128 << N */
    uint8_t gap4a;        /* gap bytes from the index pulse */
    uint8_t gap1;         /* gap bytes after the IAM (WFLAG_IAM only) */
    uint8_t gap2;         /* gap bytes between ID and data fields */
    uint8_t gap3;         /* gap bytes after each data field */
    uint8_t gap_byte;     /* gap value: normally FM 0xFF, MFM 0x4E */
    uint8_t _rsvd;
};                        /* 12 bytes */
#define WFLAG_IAM      (1u<<0) /* write an index address mark */
struct packed gw_write_sector {
    uint8_t c, h, r, n;   /* ID field to write */
    uint8_t flags;        /* WSEC_* */
    uint8_t disk_id[2];   /* LENC_C64_GCR: the disk ID, in the BAM's order
                           * (track 18 sector 0, bytes A2 and A3). Apple II:
                           * the volume in disk_id[0]. Else 0 */
    uint8_t _rsvd;
};                        /* 8 bytes */
#define WSEC_DELETED   (1u<<0) /* deleted data mark (0xF8) */
/* Reply to CMD_WRITE_TRACK, sent once the track has been written. */
struct packed gw_write_result {
    uint8_t status;       /* ACK_OKAY, ACK_NO_INDEX, ACK_FLUX_UNDERFLOW,
                           * ACK_TRACK_TOO_LONG */
    uint8_t nr_sectors;
    uint16_t track_bytes; /* encoded bytes from the index to the last CRC */
    uint32_t index_us;    /* revolution time measured while writing */
    uint32_t elapsed_us;  /* command start to finish */
    uint32_t _rsvd;
};                        /* 16 bytes */

/* CMD_SWITCH_FW_MODE */
#define FW_MODE_BOOTLOADER 0
#define FW_MODE_NORMAL     1

/*
 * Local variables:
 * mode: C
 * c-file-style: "Linux"
 * c-basic-offset: 4
 * tab-width: 4
 * indent-tabs-mode: nil
 * End:
 */
