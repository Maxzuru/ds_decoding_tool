#include <stdint.h>

/*----- CCSDS packet primary header. -----*/

typedef struct {

    uint8_t StreamId[2]; /* packet identifier word (stream ID) */
    /*  bits  shift   ------------ description ---------------- */
    /* 0x07FF    0  : application ID                            */
    /* 0x0800   11  : secondary header: 0 = absent, 1 = present */
    /* 0x1000   12  : packet type:      0 = TLM, 1 = CMD        */
    /* 0xE000   13  : CCSDS version, always set to 0            */

    uint8_t Sequence[2]; /* packet sequence word */
    /*  bits  shift   ------------ description ---------------- */
    /* 0x3FFF    0  : sequence count                            */
    /* 0xC000   14  : segmentation flags:  3 = complete packet  */

    uint8_t Length[2]; /* packet length word */
    /*  bits  shift   ------------ description ---------------- */
    /* 0xFFFF    0  : (total packet length) - 7                 */

} __attribute__((packed)) CCSDS_PriHdr_t;

/* CCSDS_TIME_SIZE is specific to the selected CFE_SB time format */
/* 32 bits seconds + 16 bits subseconds */
#define CCSDS_TIME_SIZE 6
typedef struct {

    uint8_t Time[CCSDS_TIME_SIZE];

} __attribute__((packed)) CCSDS_TlmSecHdr_t;

typedef struct {
    CCSDS_PriHdr_t Pri;    /**< \brief CCSDS Primary Header #CCSDS_PriHdr_t */
    CCSDS_TlmSecHdr_t Sec; /**< \brief CCSDS Telemetry Secondary Header #CCSDS_TlmSecHdr_t */
} __attribute__((packed)) CFE_SB_TlmHdr_t;

#define CFE_SB_TLM_HDR_SIZE (sizeof(CFE_SB_TlmHdr_t)) /**< \brief Size of #CFE_SB_TlmHdr_t in bytes */
#define OS_MAX_PATH_LEN 32

typedef struct {
    uint8_t TlmHeader[CFE_SB_TLM_HDR_SIZE]; /**< \brief cFE Software Bus
                                               telemetry message header */

    uint8_t CmdAcceptedCounter;   /**< \dstlmmnemonic \DS_CMDPC
                                     \brief Count of valid commands received */
    uint8_t CmdRejectedCounter;   /**< \dstlmmnemonic \DS_CMDEC
                                     \brief Count of invalid commands received */
    uint8_t DestTblLoadCounter;   /**< \dstlmmnemonic \DS_DESTLOADCNT
                                     \brief Count of destination file table loads */
    uint8_t DestTblErrCounter;    /**< \dstlmmnemonic \DS_DESTPTRERRCNT
                                     \brief Count of failed attempts to get table
                                     data pointer */
    uint8_t FilterTblLoadCounter; /**< \dstlmmnemonic \DS_FILTERLOADCNT
                                     \brief Count of packet filter table loads */
    uint8_t FilterTblErrCounter;  /**< \dstlmmnemonic \DS_FILTERPTRERRCNT
                                     \brief Count of failed attempts to get table
                                     data pointer */
    uint8_t AppEnableState;       /**< \dstlmmnemonic \DS_APPENASTATE
                                     \brief Application enable/disable state */
    uint8_t Spare8;               /**< \brief Structure alignment padding */

    uint16_t FileWriteCounter;               /**< \dstlmmnemonic \DS_FILEWRITECNT
                                                \brief Count of good destination file writes */
    uint16_t FileWriteErrCounter;            /**< \dstlmmnemonic \DS_FILEWRITEERRCNT
                                                \brief Count of bad destination file writes */
    uint16_t FileUpdateCounter;              /**< \dstlmmnemonic \DS_FILEUPDCNT
                                                \brief Count of good updates to secondary
                                                header */
    uint16_t FileUpdateErrCounter;           /**< \dstlmmnemonic \DS_FILEUPDERRCNT
                                                \brief Count of bad updates to secondary
                                                header */
    uint32_t DisabledPktCounter;             /**< \dstlmmnemonic \DS_DISABLEDPKTCNT
                                                \brief Count of packets discarded (DS was
                                                disabled) */
    uint32_t IgnoredPktCounter;              /**< \dstlmmnemonic \DS_IGNOREDPKTCNT
                                                \brief Count of packets discarded.  Incoming
                                                packets will be discarded when:       <ul> <li>
                                                The File       and/or Filter Table has failed to load
                                                </li>       <li>       A packet (that is not a DS HK or
                                                command packet)       has been received that is not
                                                listed in the Filter       Table </li> </ul> */
    uint32_t FilteredPktCounter;             /**< \dstlmmnemonic \DS_FILTEREDPKTCNT
                                                \brief Count of packets discarded (failed
                                                filter test) */
    uint32_t PassedPktCounter;               /**< \dstlmmnemonic \DS_PASSEDPKTCNT
                                                \brief Count of packets that passed filter test */
    char FilterTblFilename[OS_MAX_PATH_LEN]; /**< \dstlmmnemonic \DS_FILTERTBL
                                                  \brief Name of filter table
                                                file */
} __attribute__((packed)) DS_HkPacket_t;
