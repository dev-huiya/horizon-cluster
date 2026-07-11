#!/usr/bin/env python3
"""
dbc_codegen.py  —  Tesla Cluster V1 Signal Code Generator

Reads Model3CAN.dbc (optional) and generates:
  src/can/generated/signal_cache.h      — PtSignalCache, VhSignalCache structs
  src/can/generated/decode_pt.cpp       — DecodePt(frame, cache)
  src/can/generated/decode_vh.cpp       — DecodeVh(frame, cache)
  src/can/generated/snapshot.h          — SignalCacheSnapshot (memcpy target)
  platform/windows/generated/encode_pt.cpp  — EncodePt signals → frames
  platform/windows/generated/encode_vh.cpp  — EncodeVh signals → frames

If DBC is not found, stub implementations are generated so the project
still compiles. Replace stubs with real decode once you have the DBC.

Usage:
  python tools/dbc_codegen.py [--dbc tools/Model3CAN.dbc] [--out-src src/can/generated] [--out-win platform/windows/generated]
"""

import argparse
import os
import sys
import struct
from pathlib import Path
from datetime import datetime

# ---------------------------------------------------------------------------
# V1 signal manifest  (DBC name, CAN ID, start bit, length, scale, offset, type, note)
#
# Bit positions/scales verified against tools/Model3CAN.dbc (see docs/can-id-map.md
# and docs/can-telltales.md). Bus split is the physical CAN the cluster taps:
#   PT = Chassis-side frames (speed, DAS/autopilot, ESP brake status)
#   VH = Vehicle-side frames (drive status, lighting, body, alert matrix)
# Intel byte order (@1+), little-endian bit numbering.
# ---------------------------------------------------------------------------
V1_SIGNALS = {
    "PT": [
        # (field_name,                 can_id,  start, len, scale,        offset, c_type,    unit_note)
        # --- 0x3D9 UI_gpsVehicleSpeed (985) ---
        ("UI_gpsVehicleSpeed",         0x3D9,   24,  16,  0.00390625,     0.0,  "float",   "kph (always metric in DBC)"),
        ("UI_mapSpeedLimitUnits",      0x3D9,   46,   1,  1.0,            0.0,  "uint8_t", "0=MPH,1=KPH"),
        # --- 0x399 DAS_status (921) ---
        ("DAS_autopilotState",         0x399,    0,   4,  1.0,            0.0,  "uint8_t", "see ApState enum"),
        ("DAS_blindSpotRearLeft",      0x399,    4,   2,  1.0,            0.0,  "uint8_t", "0=none,1=L1,2=L2,3=SNA"),
        ("DAS_blindSpotRearRight",     0x399,    6,   2,  1.0,            0.0,  "uint8_t", "0=none,1=L1,2=L2,3=SNA"),
        ("DAS_fusedSpeedLimit",        0x399,    8,   5,  5.0,            0.0,  "float",   "kph/mph, step 5"),
        ("DAS_forwardCollisionWarning",0x399,   22,   2,  1.0,            0.0,  "uint8_t", "0=none,1=FCW,3=SNA"),
        ("DAS_sideCollisionAvoid",     0x399,   32,   2,  1.0,            0.0,  "uint8_t", "0=none,1=L,2=R"),
        ("DAS_sideCollisionWarning",   0x399,   34,   2,  1.0,            0.0,  "uint8_t", "0=none,1=L,2=R,3=L+R"),
        ("DAS_laneDepartureWarning",   0x399,   37,   3,  1.0,            0.0,  "uint8_t", "0=none,1=L,2=R,3=Lsev,4=Rsev"),
        ("DAS_autopilotHandsOnState",  0x399,   42,   4,  1.0,            0.0,  "uint8_t", "hands-on nag escalation"),
        # --- 0x2B9 DAS_control (697) ---
        ("DAS_setSpeed",               0x2B9,    0,  12,  0.1,            0.0,  "float",   "kph, 409.5=SNA"),
        ("DAS_aebEvent",               0x2B9,   16,   2,  1.0,            0.0,  "uint8_t", "0=off,1=active,2=fault"),
        # --- 0x389 DAS_status2 (905) ---
        ("DAS_accSpeedLimit",          0x389,    0,  10,  0.2,            0.0,  "float",   "mph, 0=none,204.6=SNA"),
        ("DAS_pmmObstacleSeverity",    0x389,   10,   3,  1.0,            0.0,  "uint8_t", "0=none..5=crashFront,7=SNA"),
        ("DAS_longCollisionWarning",   0x389,   48,   4,  1.0,            0.0,  "uint8_t", "0=none, class, 15=SNA"),
        # --- 0x3F8 UI_driverAssistControl (1016) ---
        ("UI_adaptiveSetSpeedEnable",  0x3F8,   39,   1,  1.0,            0.0,  "uint8_t", "adaptive set-speed on"),
        # --- 0x2D3 UI_solarData (723) ---
        ("UI_isSunUp",                 0x2D3,   25,   2,  1.0,            0.0,  "uint8_t", "0=night,1=day,3=SNA"),
        # --- 0x145 ESP_status (325) ---
        ("ESP_ebdFaultLamp",           0x145,   16,   1,  1.0,            0.0,  "uint8_t", "red brake (EBD)"),
        ("ESP_absFaultLamp",           0x145,   17,   1,  1.0,            0.0,  "uint8_t", "amber ABS"),
        ("ESP_espFaultLamp",           0x145,   18,   1,  1.0,            0.0,  "uint8_t", "amber ESC solid=fault"),
        ("ESP_espLampFlash",           0x145,   20,   1,  1.0,            0.0,  "uint8_t", "ESC flashing=active"),
        ("ESP_brakeLamp",              0x145,   21,   1,  1.0,            0.0,  "uint8_t", "brake lamp on"),
        ("ESP_absBrakeEvent2",         0x145,   22,   2,  1.0,            0.0,  "uint8_t", "ABS active: 0=not active,1=front+rear,2=front,3=rear"),
    ],
    "VH": [
        # --- 0x118 DriveSystemStatus (280) ---
        ("DI_gear",                    0x118,   21,   3,  1.0,            0.0,  "uint8_t", "0=INVALID,1=P,2=R,3=N,4=D,7=SNA"),
        ("DI_systemState",             0x118,   16,   3,  1.0,            0.0,  "uint8_t", "0=unavail..5=enable"),
        ("DI_regenLight",              0x118,   26,   1,  1.0,            0.0,  "uint8_t", "regen limited telltale"),
        ("DI_tractionControlMode",     0x118,   40,   3,  1.0,            0.0,  "uint8_t", "0=std,1=slipStart,6=offroad"),
        ("DI_epbRequest",              0x118,   44,   2,  1.0,            0.0,  "uint8_t", "0=none,1=PARK,2=UNPARK"),
        # --- 0x123 UI_alertMatrix1 (291) ---
        ("UI_a001_DriverDoorOpen",     0x123,    0,   1,  1.0,            0.0,  "uint8_t", "driver door open"),
        ("UI_a002_DoorOpen",           0x123,    1,   1,  1.0,            0.0,  "uint8_t", "other door open"),
        ("UI_a003_TrunkOpen",          0x123,    2,   1,  1.0,            0.0,  "uint8_t", "trunk open"),
        ("UI_a004_FrunkOpen",          0x123,    3,   1,  1.0,            0.0,  "uint8_t", "frunk open"),
        ("UI_a013_TPMSHardWarning",    0x123,   12,   1,  1.0,            0.0,  "uint8_t", "tire pressure hard"),
        ("UI_a014_TPMSSoftWarning",    0x123,   13,   1,  1.0,            0.0,  "uint8_t", "tire pressure soft"),
        ("UI_a015_TPMSOverPressureWarning", 0x123, 14, 1, 1.0,           0.0,  "uint8_t", "tire over-pressure"),
        ("UI_a016_TPMSTemperatureWarning",  0x123, 15, 1, 1.0,           0.0,  "uint8_t", "tire temperature"),
        ("UI_a017_TPMSSystemFault",    0x123,   16,   1,  1.0,            0.0,  "uint8_t", "TPMS fault (blink)"),
        ("UI_a018_SlipStartOn",        0x123,   17,   1,  1.0,            0.0,  "uint8_t", "traction/slip start on"),
        ("UI_a019_ParkBrakeFault",     0x123,   18,   1,  1.0,            0.0,  "uint8_t", "park brake electrical fault"),
        ("UI_a021_RearSeatbeltUnbuckled", 0x123, 20,  1,  1.0,           0.0,  "uint8_t", "rear seatbelt unbuckled"),
        ("UI_a031_BrakeFluidLow",      0x123,   30,   1,  1.0,            0.0,  "uint8_t", "brake fluid low (red)"),
        # --- 0x3F5 VCFRONT_lighting (1013) ---
        ("VCFRONT_turnSignalLeftStatus",  0x3F5, 50,  2,  1.0,           0.0,  "uint8_t", "0=OFF,1=ON,2=FAULT,3=SNA"),
        ("VCFRONT_turnSignalRightStatus", 0x3F5, 52,  2,  1.0,           0.0,  "uint8_t", "0=OFF,1=ON,2=FAULT,3=SNA"),
        ("VCFRONT_lowBeamLeftStatus",  0x3F5,   28,   2,  1.0,            0.0,  "uint8_t", "0=OFF,1=ON,2=FAULT,3=SNA"),
        ("VCFRONT_highBeamLeftStatus", 0x3F5,   32,   2,  1.0,            0.0,  "uint8_t", "0=OFF,1=ON,2=FAULT,3=SNA"),
        ("VCFRONT_fogLeftStatus",      0x3F5,   40,   2,  1.0,            0.0,  "uint8_t", "0=OFF,1=ON,2=FAULT,3=SNA"),
        ("VCFRONT_fogRightStatus",     0x3F5,   42,   2,  1.0,            0.0,  "uint8_t", "0=OFF,1=ON,2=FAULT,3=SNA"),
        # --- 0x3E3 VCRIGHT_lightStatus (995) ---
        ("VCRIGHT_rearFogLightStatus", 0x3E3,    8,   2,  1.0,            0.0,  "uint8_t", "0=OFF,1=ON,2=FAULT,3=SNA"),
        # --- 0x3B3 UI_vehicleControl2 (947) ---
        ("UI_lightSwitch",             0x3B3,    9,   3,  1.0,            0.0,  "uint8_t", "0=AUTO,1=ON,2=PARKING,3=OFF,4=SNA"),
        # --- 0x3A1 VCFRONT_vehicleStatus (929) ---
        ("VCFRONT_driverUnbuckled",    0x3A1,   32,   2,  1.0,            0.0,  "uint8_t", "1=occupied+unbuckled"),
        ("VCFRONT_passengerUnbuckled", 0x3A1,   34,   2,  1.0,            0.0,  "uint8_t", "1=occupied+unbuckled"),
        # --- 0x273 UI_vehicleControl (627) ---
        ("UI_autoHighBeamEnabled",     0x273,   41,   1,  1.0,            0.0,  "uint8_t", "auto high beam setting"),
        # --- 0x293 UI_chassisControl (659) ---
        ("UI_parkBrakeRequest",        0x293,    5,   2,  1.0,            0.0,  "uint8_t", "0=idle,1=pressed"),
        ("UI_trailerMode",             0x293,   12,   1,  1.0,            0.0,  "uint8_t", "trailer mode on"),
        ("UI_distanceUnits",           0x293,   13,   1,  1.0,            0.0,  "uint8_t", "0=km,1=miles"),
        # --- 0x2B6 DI_chassisControlStatus (694) ---
        ("DI_vehicleHoldTelltaleOn",   0x2B6,   10,   1,  1.0,            0.0,  "uint8_t", "vehicle hold active"),
        # --- 0x267 DI_vehicleEstimates (615) ---
        ("DI_trailerDetected",         0x267,   12,   1,  1.0,            0.0,  "uint8_t", "trailer detected"),
        # --- 0x1D6 DI_limits (470) ---
        ("DI_limitRegenPower",         0x1D6,    7,   1,  1.0,            0.0,  "uint8_t", "regen power limited"),
        ("DI_limitRegenTorque",        0x1D6,   11,   1,  1.0,            0.0,  "uint8_t", "regen torque limited"),
        # --- 0x334 UI_powertrainControl (820) ---
        ("UI_systemPowerLimit",        0x334,    0,   5,  20.0,          20.0,  "float",   "kW"),
        # --- 0x3E9 DAS_bodyControls (1001) ---
        ("DAS_highLowBeamDecision",    0x3E9,   11,   2,  1.0,            0.0,  "uint8_t", "0=undec,1=off,2=on,3=SNA"),
        ("DAS_hazardLightRequest",     0x3E9,    2,   2,  1.0,            0.0,  "uint8_t", "0=off,1=on"),
        # --- 0x33A UI_rangeSOC (826) ---
        ("UI_SOC",                     0x33A,   48,   7,  1.0,            0.0,  "uint8_t", "battery %"),
        ("UI_Range",                   0x33A,    0,  10,  1.0,            0.0,  "uint16_t","range (mi) — builder→km"),
        ("UI_idealRange",              0x33A,   16,  10,  1.0,            0.0,  "uint16_t","ideal range (mi)"),
        # --- 0x3F3 UI_odometer (1011) ---
        ("UI_odometer",                0x3F3,    0,  24,  0.1,            0.0,  "float",   "odometer (km)"),
        # --- 0x266 RearInverterPower (614) / 0x2E5 FrontInverterPower (741) ---
        # 11-bit SIGNED raw (@1-); builder sign-extends then x0.5 = kW.
        ("RearPower266",               0x266,    0,  11,  1.0,            0.0,  "uint16_t","rear motor power raw"),
        ("FrontPower2E5",              0x2E5,    0,  11,  1.0,            0.0,  "uint16_t","front motor power raw"),
    ],
}

FRAME_TYPES = {
    "PT": "PtFrame",
    "VH": "VhFrame",
    "CH": "ChFrame",
    "BD": "BdFrame",
}

CACHE_TYPES = {
    "PT": "PTSignalCache",
    "VH": "VHSignalCache",
    "CH": "ChSignalCache",
    "BD": "BdSignalCache",
}

HEADER = f"// AUTO-GENERATED by tools/dbc_codegen.py - {datetime.now().strftime('%Y-%m-%d %H:%M')}\n// DO NOT EDIT MANUALLY. Re-run dbc_codegen.py to regenerate.\n"


def extract_bits_expr(start: int, length: int) -> str:
    """Return a C expression that extracts 'length' bits starting at 'start'
    from an 8-byte data[] array (Intel byte order / little-endian bit numbering)."""
    byte_start = start // 8
    bit_offset = start % 8
    mask = (1 << length) - 1
    if length <= 8 and bit_offset + length <= 8:
        return f"((data[{byte_start}] >> {bit_offset}) & 0x{mask:02X}U)"
    # Multi-byte: assemble from bytes
    parts = []
    bits_collected = 0
    b = byte_start
    bo = bit_offset
    while bits_collected < length:
        bits_in_byte = min(8 - bo, length - bits_collected)
        m = (1 << bits_in_byte) - 1
        part = f"((uint32_t)((data[{b}] >> {bo}) & 0x{m:02X}U) << {bits_collected})"
        parts.append(part)
        bits_collected += bits_in_byte
        b += 1
        bo = 0
    return " | ".join(parts)


def try_parse_dbc(dbc_path: str) -> dict:
    """Very minimal DBC parser: returns {signal_name: (can_id, start, len, scale, offset)}."""
    signals = {}
    if not os.path.exists(dbc_path):
        return signals
    current_id = None
    with open(dbc_path, "r", encoding="utf-8", errors="replace") as f:
        for line in f:
            line = line.strip()
            if line.startswith("BO_ "):
                parts = line.split()
                current_id = int(parts[1])
            elif line.startswith("SG_") and current_id is not None:
                # SG_ SignalName : start_bit|length@byte_order value_type (scale,offset) ...
                try:
                    name = line.split()[1]
                    bit_info = line.split(":")[1].strip().split()[0]
                    start_str, rest = bit_info.split("|")
                    length_str = rest.split("@")[0]
                    factor_str = line.split("(")[1].split(",")[0]
                    offset_str = line.split("(")[1].split(",")[1].split(")")[0]
                    signals[name] = (current_id, int(start_str), int(length_str),
                                     float(factor_str), float(offset_str))
                except Exception:
                    pass
    return signals


# ---------------------------------------------------------------------------
# Generators
# ---------------------------------------------------------------------------

def gen_signal_cache_h(out_dir: Path, dbc_signals: dict) -> None:
    lines = [HEADER, "#pragma once", "#include <cstdint>", ""]
    lines += [
        "// Per-bus signal caches generated from V1 signal manifest.",
        "// Field names are DBC signal names — do NOT rename them here.",
        "// Timestamps are updated by the corresponding decode function.",
        "",
    ]

    for bus, signals in V1_SIGNALS.items():
        lines.append(f"struct {bus}SignalCache {{")
        for sig in signals:
            field_name = sig[0]
            ctype      = sig[6]
            lines.append(f"    {ctype:<12} {field_name} = 0;")
            lines.append(f"    uint32_t     {field_name}_ts = 0;  // last update ms")
        lines.append("};")
        lines.append("")

    lines += [
        "struct ChSignalCache {};  // 1.0+",
        "struct BdSignalCache {};  // 1.0+",
        "",
        "struct SignalCache {",
        "    PTSignalCache pt;",
        "    VHSignalCache vh;",
        "    ChSignalCache ch;",
        "    BdSignalCache bd;",
        "};",
        "",
        "// Snapshot is a plain copy of SignalCache taken at tick time.",
        "// VehicleStateBuilder reads ONLY the snapshot, never the live cache.",
        "using SignalCacheSnapshot = SignalCache;",
        "",
    ]
    (out_dir / "signal_cache.h").write_text("\n".join(lines), encoding="utf-8")
    print(f"  [gen] {out_dir / 'signal_cache.h'}")


def gen_decode_cpp(out_dir: Path, bus: str, signals: list, dbc_signals: dict) -> None:
    fname = f"decode_{bus.lower()}.cpp"
    frame_type = FRAME_TYPES[bus]
    cache_type = CACHE_TYPES[bus]

    lines = [HEADER,
             f'#include "signal_cache.h"',
             f'#include "../can_frame.h"',
             "#include <cstdint>",
             "",
             f"// Decode a single {bus} CAN frame into the {cache_type}.",
             f"// Called from DecodeTask. Only known IDs are processed; others are silently dropped.",
             "",
             f"void Decode{bus}(const {frame_type}& frame, {cache_type}& cache, uint32_t now_ms) {{",
             "    const uint8_t* data = frame.data;",
             "    switch (frame.id) {",
             ]

    # Group signals by CAN ID
    by_id: dict = {}
    for sig in signals:
        fname_s, can_id = sig[0], sig[1]
        by_id.setdefault(can_id, []).append(sig)

    for can_id, sigs in sorted(by_id.items()):
        lines.append(f"        case 0x{can_id:03X}U:")
        for sig in sigs:
            fname_s, _, start, length, scale, offset, ctype, _ = sig
            raw_expr = extract_bits_expr(start, length)
            if ctype == "float":
                lines.append(f"            cache.{fname_s} = ({ctype})({raw_expr}) * {scale}f + {offset}f;")
            else:
                lines.append(f"            cache.{fname_s} = ({ctype})({raw_expr});")
            lines.append(f"            cache.{fname_s}_ts = now_ms;")
        lines.append("            break;")

    lines += [
        "        default:",
        "            break;",
        "    }",
        "}",
        "",
    ]
    (out_dir / fname).write_text("\n".join(lines), encoding="utf-8")
    print(f"  [gen] {out_dir / fname}")


def gen_encode_cpp(out_dir: Path, bus: str, signals: list) -> None:
    fname = f"encode_{bus.lower()}.cpp"
    frame_type = FRAME_TYPES[bus]
    cache_type = CACHE_TYPES[bus]

    lines = [HEADER,
             f'#include "../../../src/can/generated/signal_cache.h"',
             f'#include "../../../src/can/can_frame.h"',
             "#include <cstring>",
             "#include <cstdint>",
             "",
             "// Windows-only DBC encoder.",
             "// VirtualVehicle calls these to produce CAN frames for the queues.",
             "",
             ]

    by_id: dict = {}
    for sig in signals:
        fname_s, can_id = sig[0], sig[1]
        by_id.setdefault(can_id, []).append(sig)

    for can_id, sigs in sorted(by_id.items()):
        lines.append(f"{frame_type} Encode{bus}_0x{can_id:03X}(const {cache_type}& cache) {{")
        lines.append(f"    {frame_type} f{{}};")
        lines.append(f"    f.id  = 0x{can_id:03X}U;")
        lines.append(f"    f.dlc = 8;")
        lines.append( "    std::memset(f.data, 0, 8);")
        for sig in sigs:
            fname_s, _, start, length, scale, offset, ctype, _ = sig
            mask = (1 << length) - 1
            if ctype == "float":
                raw = f"(uint32_t)((cache.{fname_s} - {offset}f) / {scale}f)"
            else:
                raw = f"(uint32_t)(cache.{fname_s})"
            lines.append(f"    {{")
            lines.append(f"        uint32_t raw_ = {raw} & 0x{mask:X}U;")
            # Write the raw value bit-by-bit across as many bytes as needed
            bits_written = 0
            bit_pos = start
            while bits_written < length:
                byte_idx = bit_pos // 8
                bit_off  = bit_pos % 8
                bits_in_byte = min(8 - bit_off, length - bits_written)
                byte_mask = (1 << bits_in_byte) - 1
                lines.append(
                    f"        f.data[{byte_idx}] |= (uint8_t)(((raw_ >> {bits_written}) & 0x{byte_mask:X}U) << {bit_off});"
                )
                bits_written += bits_in_byte
                bit_pos += bits_in_byte
            lines.append(f"    }}")
        lines.append("    return f;")
        lines.append("}")
        lines.append("")

    (out_dir / fname).write_text("\n".join(lines), encoding="utf-8")
    print(f"  [gen] {out_dir / fname}")


# ---------------------------------------------------------------------------
# Main
# ---------------------------------------------------------------------------

def main() -> None:
    ap = argparse.ArgumentParser()
    ap.add_argument("--dbc",     default="tools/Model3CAN.dbc")
    ap.add_argument("--out-src", default="src/can/generated")
    ap.add_argument("--out-win", default="platform/windows/generated")
    args = ap.parse_args()

    src_dir = Path(args.out_src)
    win_dir = Path(args.out_win)
    src_dir.mkdir(parents=True, exist_ok=True)
    win_dir.mkdir(parents=True, exist_ok=True)

    dbc_signals = try_parse_dbc(args.dbc)
    if dbc_signals:
        print(f"DBC loaded: {args.dbc} ({len(dbc_signals)} signals)")
    else:
        print(f"DBC not found or empty - generating stubs from V1 manifest: {args.dbc}")

    gen_signal_cache_h(src_dir, dbc_signals)

    for bus, signals in V1_SIGNALS.items():
        gen_decode_cpp(src_dir, bus, signals, dbc_signals)
        gen_encode_cpp(win_dir, bus, signals)

    print("Codegen complete.")


if __name__ == "__main__":
    main()
