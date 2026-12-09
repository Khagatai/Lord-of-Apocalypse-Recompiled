"""Correct depth halfword bounds in an identity-checked private GE copy."""
import hashlib
from pathlib import Path

PINNED_GE_SHA256='d9e7738f977427149a1421c74bd2d58f4cfe240394b20bf50f9e18b98c32d4fd'
BEFORE='''    uint64_t lo = base;
    uint64_t hi = (uint64_t)base + 2u * ((uint64_t)pixels - 1u);
    uint64_t min_addr, max_addr;
    ge_xor_range_extremes(lo, hi, 0x2040u, &min_addr, &max_addr);
    uint64_t end64 = max_addr + 2u;'''
AFTER='''    /* The range contains halfword addresses, not every intervening byte.
     * Including odd neighbours and then adding two made an aligned surface's
     * exclusive end one byte too large. An adjacent effect texture consequently
     * forced a depth readback on every frame. XOR preserves bit 0, so find the
     * exact extrema in halfword units and restore the original parity. */
    uint64_t lo = (uint64_t)base >> 1;
    uint64_t hi = lo + (uint64_t)pixels - 1u;
    uint64_t min_addr, max_addr;
    ge_xor_range_extremes(lo, hi, 0x1020u, &min_addr, &max_addr);
    min_addr = (min_addr << 1) | (base & 1u);
    max_addr = (max_addr << 1) | (base & 1u);
    uint64_t end64 = max_addr + 2u;'''


def render(source):
    if hashlib.sha256(source).hexdigest()!=PINNED_GE_SHA256:
        raise ValueError('Pinned GE source hash mismatch')
    text=source.decode('utf-8')
    if text.count(BEFORE)!=1:raise ValueError('Depth span anchor changed')
    return text.replace(BEFORE,AFTER)


def prepare(framework,output):
    data=render((Path(framework)/'src/rt/ge.c').read_bytes()).encode('utf-8')
    output=Path(output);output.parent.mkdir(parents=True,exist_ok=True)
    if not output.exists() or output.read_bytes()!=data:output.write_bytes(data)
    return dict(upstream_sha256=PINNED_GE_SHA256,generated_sha256=hashlib.sha256(data).hexdigest(),
                adapter_sha256=hashlib.sha256(Path(__file__).read_bytes()).hexdigest(),
                scope='exact XOR-mapped depth halfword span; guest pixels and timing unchanged')
