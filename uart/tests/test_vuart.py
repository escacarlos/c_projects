import ctypes
from pathlib import Path
import pytest

DLL_PATH = Path(__file__).resolve().parent.parent / "build" / "vuart.dll"
lib = ctypes.CDLL(str(DLL_PATH))

# Error codes matching include/vuart_drv.h
VUART_OK = 0
VUART_ERR_PARAM = -1
VUART_ERR_NOT_READY = -2
VUART_ERR_OVERRUN = -3
VUART_ERR_TIMEOUT = -4

# Status bits matching include/vuart_regs.h
VUART_STAT_READY = 1 << 0
VUART_STAT_TX_FULL = 1 << 1
VUART_STAT_RX_AVAIL = 1 << 2
VUART_STAT_ERR_OVERRUN = 1 << 7

FIFO_CAP = 16

lib.vsim_create.restype = ctypes.c_void_p
lib.vsim_create.argtypes = []

lib.vsim_destroy.argtypes = [ctypes.c_void_p]
lib.vsim_destroy.restype = None

lib.vsim_init.argtypes = [ctypes.c_void_p, ctypes.c_bool]
lib.vsim_init.restype = ctypes.c_int

lib.vsim_recover.argtypes = [ctypes.c_void_p, ctypes.c_bool]
lib.vsim_recover.restype = ctypes.c_int

lib.vsim_write.argtypes = [
    ctypes.c_void_p,
    ctypes.POINTER(ctypes.c_uint8),
    ctypes.c_size_t,
    ctypes.c_uint32,
    ctypes.POINTER(ctypes.c_size_t),
]
lib.vsim_write.restype = ctypes.c_int

lib.vsim_read.argtypes = [
    ctypes.c_void_p,
    ctypes.POINTER(ctypes.c_uint8),
    ctypes.c_size_t,
    ctypes.POINTER(ctypes.c_size_t),
]
lib.vsim_read.restype = ctypes.c_int

lib.vsim_tick.argtypes = [ctypes.c_void_p, ctypes.c_uint32]
lib.vsim_tick.restype = None

lib.vsim_set_stall.argtypes = [ctypes.c_void_p, ctypes.c_bool]
lib.vsim_set_stall.restype = None

lib.vsim_inject_rx.argtypes = [
    ctypes.c_void_p,
    ctypes.POINTER(ctypes.c_uint8),
    ctypes.c_size_t,
]
lib.vsim_inject_rx.restype = ctypes.c_bool

lib.vsim_status.argtypes = [ctypes.c_void_p]
lib.vsim_status.restype = ctypes.c_uint32


@pytest.fixture
def sim():
    ctx = lib.vsim_create()
    assert ctx is not None
    assert lib.vsim_init(ctx, True) == VUART_OK
    yield ctx
    lib.vsim_destroy(ctx)


def test_loopback_transfer(sim):
    msg = b"PYTEST_VUART"
    buf = (ctypes.c_uint8 * len(msg))(*msg)
    written = ctypes.c_size_t(0)

    rc = lib.vsim_write(sim, buf, len(msg), 10, ctypes.byref(written))
    assert rc == VUART_OK
    assert written.value == len(msg)

    lib.vsim_tick(sim, len(msg))

    out = (ctypes.c_uint8 * 32)()
    got = ctypes.c_size_t(0)
    rc = lib.vsim_read(sim, out, len(out), ctypes.byref(got))
    assert rc == VUART_OK
    assert bytes(out[: got.value]) == msg


def test_tx_stall_timeout_and_recovery(sim):
    assert lib.vsim_recover(sim, False) == VUART_OK
    lib.vsim_set_stall(sim, True)

    payload = b"0123456789ABCDEF_EXTRA"
    buf = (ctypes.c_uint8 * len(payload))(*payload)
    written = ctypes.c_size_t(0)

    rc = lib.vsim_write(sim, buf, len(payload), 5, ctypes.byref(written))
    assert rc == VUART_ERR_TIMEOUT
    assert written.value == FIFO_CAP
    assert (lib.vsim_status(sim) & VUART_STAT_TX_FULL) != 0

    lib.vsim_set_stall(sim, False)
    lib.vsim_tick(sim, FIFO_CAP)
    assert lib.vsim_recover(sim, True) == VUART_OK
    assert (lib.vsim_status(sim) & VUART_STAT_TX_FULL) == 0


def test_rx_overrun_latches_and_recovers(sim):
    assert lib.vsim_recover(sim, False) == VUART_OK

    incoming = bytes(range(1, 21))  # 20 bytes into a 16-byte FIFO
    buf = (ctypes.c_uint8 * len(incoming))(*incoming)
    all_ok = lib.vsim_inject_rx(sim, buf, len(incoming))
    assert all_ok is False
    assert (lib.vsim_status(sim) & VUART_STAT_ERR_OVERRUN) != 0

    out = (ctypes.c_uint8 * 32)()
    got = ctypes.c_size_t(0)
    rc = lib.vsim_read(sim, out, len(out), ctypes.byref(got))
    assert rc == VUART_ERR_OVERRUN
    assert got.value == FIFO_CAP
    assert bytes(out[: got.value]) == incoming[:FIFO_CAP]

    assert lib.vsim_recover(sim, True) == VUART_OK
    assert (lib.vsim_status(sim) & VUART_STAT_ERR_OVERRUN) == 0


def test_write_before_init_returns_not_ready():
    ctx = lib.vsim_create()
    assert ctx is not None
    try:
        msg = b"A"
        buf = (ctypes.c_uint8 * 1)(*msg)
        written = ctypes.c_size_t(0)
        rc = lib.vsim_write(ctx, buf, 1, 5, ctypes.byref(written))
        assert rc == VUART_ERR_NOT_READY
    finally:
        lib.vsim_destroy(ctx)