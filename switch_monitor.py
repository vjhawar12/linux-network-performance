import ctypes
import ctypes.util
from enum import IntEnum

libc_path = ctypes.util.find_library("c")
libc = ctypes.CDLL(libc_path)

class SpiRet(IntEnum):
    SPI_TRANSFER_FINISHED = (1 << 0),
    SPI_RETRIES_EXCEEDED  = (1 << 1),
    SPI_WAITING_FOR_DATA  = (1 << 2),
    SPI_BUS_OWNED         = (1 << 3),
    SPI_SETUP_FAILED      = (1 << 4),
    SPI_SETUP_SUCCESS     = (1 << 5),
    SPI_ERR_UNKNOWN       = (1 << 6)

class SpiMode(IntEnum):
    SPI_MODE_0 = 0,
    SPI_MODE_1 = 1,
    SPI_MODE_2 = 2,
    SPI_MODE_3 = 3

class SpiSetup(ctypes.Structure):
    _fields_ = [
        ("mode", ctypes.c_int),
        ("bitrate_hz", ctypes.c_uint32),
        ("bytes_to_xfer", ctypes.c_uint16),
        ("active_cs_low", ctypes.c_bool),
        ("idle_cs_high", ctypes.c_bool),
        ("timeout_ms", ctypes.c_ssize_t)
    ]

class SwitchStats(ctypes.Structure):
    _fields_ = [
        ("rx_bad_bytes_delta", ctypes.c_uint32),
        ("rx_bad_bytes_prev", ctypes.c_uint32),
        ("rx_crc_errors", ctypes.c_uint32),
        ("rx_undersize_errors", ctypes.c_uint32),
        ("rx_oversize_errors", ctypes.c_uint32),
        ("frames_discarded_by_ingress_analyzer", ctypes.c_uint64),
        ("frames_discarded_by_egress_queues", ctypes.c_uint64)
    ]

class PortConf(ctypes.Structure):
    _fields_ = [
        ("port_index", ctypes.c_uint8),
        ("mac_target", ctypes.c_uint32),
        ("is_10g", ctypes.c_bool),
        ("ana_drop_slot", ctypes.c_uint8),
        ("xqs_stat_view", ctypes.c_uint32),
        ("xqs_cnt_idx", ctypes.c_uint32)
    ]

class LibusbDevice(ctypes.Structure):
    pass

class LibusbDeviceHandle(ctypes.Structure):
    pass

class SpiContext(ctypes.Structure):
    pass

VTSS_FLA_IO_ORIGIN1_OFFSET = 0x02000000

def VTSS_FLA_IO_OFFSET1(offset):
    return (VTSS_FLA_IO_ORIGIN1_OFFSET + (offset))

VTSS_TO_DEV10G_0 = (VTSS_FLA_IO_OFFSET1(0x01008000) >> 2)
VTSS_TO_DEV10G_1 = (VTSS_FLA_IO_OFFSET1(0x01020000) >> 2)
VTSS_TO_DEV10G_2 = (VTSS_FLA_IO_OFFSET1(0x01038000) >> 2)
VTSS_TO_DEV10G_3 = (VTSS_FLA_IO_OFFSET1(0x01058000) >> 2)
VTSS_TO_DEV10G_4 = (VTSS_FLA_IO_OFFSET1(0x01078000) >> 2)
VTSS_TO_DEV10G_5 = (VTSS_FLA_IO_OFFSET1(0x01098000) >> 2)
VTSS_TO_DEV10G_6 = (VTSS_FLA_IO_OFFSET1(0x010b8000) >> 2)
VTSS_TO_DEV10G_7 = (VTSS_FLA_IO_OFFSET1(0x010c4000) >> 2)
VTSS_TO_DEV10G_8 = (VTSS_FLA_IO_OFFSET1(0x010d0000) >> 2)
VTSS_TO_DEV10G_9 = (VTSS_FLA_IO_OFFSET1(0x010dc000) >> 2)
EXPECTED_CHIP_ID = 0x09693445

lib = ctypes.CDLL("lan9693_query/build/liblan9693_query.so")
lib.get_aggregate_switch_stats.argtypes = [ctypes.POINTER(SwitchStats)]
lib.get_aggregate_switch_stats.restype=ctypes.c_uint64
lib.spi_init.argtypes = [
    ctypes.POINTER(ctypes.POINTER(SpiContext)),
    ctypes.POINTER(SpiSetup)
]
lib.spi_init.restype = ctypes.c_int
lib.lan9693_query_init.argtypes = [
    ctypes.POINTER(SpiContext)
]
lib.lan9693_query_init.restype = ctypes.c_int
lib.lan9693_query_get_chipid.argtypes = [
    ctypes.POINTER(SpiContext)
]
lib.lan9693_query_get_chipid.restype = ctypes.c_uint32
lib.lan9693_query_update_switch_stats.argtypes = [
    ctypes.POINTER(SpiContext),
    ctypes.POINTER(SwitchStats),
    ctypes.POINTER(PortConf)
]
lib.lan9693_query_update_switch_stats.restype = ctypes.c_int
lib.spi_close.argtypes = [
    ctypes.POINTER(ctypes.POINTER(SpiContext))
]
lib.spi_close.restype = None

ctx = ctypes.POINTER(SpiContext)()
stats = SwitchStats()
port_0 = PortConf(
    port_index=0,
    mac_target=VTSS_TO_DEV10G_0,
    is_10g=True,
    ana_drop_slot=0,
    xqs_stat_view=0,
    xqs_cnt_idx=0,
)
port_1 = PortConf(
    port_index=1,
    mac_target=VTSS_TO_DEV10G_1,
    is_10g=True,
    ana_drop_slot=0,
    xqs_stat_view=0,
    xqs_cnt_idx=0,
)
setup = SpiSetup(
    mode=0, 
    bitrate_hz=5_000_000, 
    bytes_to_xfer=8, 
    active_cs_low=True, 
    idle_cs_high=True, 
    timeout_ms=50
)

def init(setup=setup):
    global ctx
    ret = lib.spi_init(ctypes.byref(ctx), ctypes.byref(setup))
    if ret != SpiRet.SPI_SETUP_SUCCESS:
        raise RuntimeError(f"SPI setup failed: {ret}")
    chipid = lib.lan9693_query_get_chipid(ctx)
    if chipid != EXPECTED_CHIP_ID:
        close() 
        raise RuntimeError(f"LAN9693 Chip ID incorrect: {chipid:#010x}")
    ret = lib.lan9693_query_init(ctx)
    if ret != SpiRet.SPI_TRANSFER_FINISHED:
        close()
        raise RuntimeError(f"SPI transfer failed: {ret}")
    return True

def monitor(stats, port):
    global ctx
    if not ctx:
        raise RuntimeError("Switch monitor not initialized")
    ret = lib.lan9693_query_update_switch_stats(
        ctx, 
        ctypes.byref(stats),
        ctypes.byref(port)
    )
    if ret != SpiRet.SPI_TRANSFER_FINISHED:
        raise RuntimeError(f"Switch statistics update failed: {ret}")
    aggregate_stats = lib.get_aggregate_switch_stats(ctypes.byref(stats))
    return aggregate_stats

def close():
    global ctx
    if ctx:
        lib.spi_close(ctypes.byref(ctx))
