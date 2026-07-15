#!/usr/bin/env python3

#
# Copyright 2025, The Android Open Source Project
#
# Licensed under the Apache License, Version 2.0 (the "License");
# you may not use this file except in compliance with the License.
# You may obtain a copy of the License at
#
#     http://www.apache.org/licenses/LICENSE-2.0
#
# Unless required by applicable law or agreed to in writing, software
# distributed under the License is distributed on an "AS IS" BASIS,
# WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
# See the License for the specific language governing permissions and
# limitations under the License.
#

"""Displays the metadata of nanoapp .so or .napp files.

Usage: python3 napp_xray.py path_or_file
"""

import argparse
import ctypes
import os
from pathlib import Path
import re
import struct
import subprocess
import sys
import tempfile


# From system/chre/platform/shared/include/chre/platform/shared/nanoapp_support_lib_dso.h
class NanoappInfoFlags(ctypes.LittleEndianStructure):
  _fields_ = [
      ("isSystemNanoapp", ctypes.c_uint8, 1),
      ("isTcmNanoapp", ctypes.c_uint8, 1),
      ("reservedFlags", ctypes.c_uint8, 6),
  ]


# As interpreted in system/chre/chre_api/include/chre_api/chre/version.h
class NanoappVersion(ctypes.LittleEndianStructure):
  _fields_ = [
      ("patch", ctypes.c_uint16),
      ("minor", ctypes.c_uint8),
      ("major", ctypes.c_uint8),
  ]

  def __str__(self):
    return f"{self.major}.{self.minor}.{self.patch}"


# From system/chre/platform/shared/include/chre/platform/shared/nanoapp_support_lib_dso.h
class ChreNslNanoappInfo(ctypes.LittleEndianStructure):
  _fields_ = [
      ("magic", ctypes.c_uint32),
      ("structMinorVersion", ctypes.c_uint8),
      ("flags", NanoappInfoFlags),
      ("reserved", ctypes.c_uint8),
      ("targetApiVersion", ctypes.c_uint32),
      ("vendor", ctypes.c_uint32),
      ("name", ctypes.c_uint32),
      ("appId", ctypes.c_uint64),
      ("appVersion", NanoappVersion),
      # entryPoints struct starts
      ("start", ctypes.c_uint32),
      ("handleEvent", ctypes.c_uint32),
      ("end", ctypes.c_uint32),
      # entryPoints struct ends
      ("appVersionString", ctypes.c_uint32),
      ("appPermissions", ctypes.c_uint32),
      ("minChreApiVersion", ctypes.c_uint32),
      ("requestedThreadPriority", ctypes.c_int8),
  ]


# From system/chre/host/common/include/chre_host/napp_header.h
class NanoAppBinaryHeader(ctypes.LittleEndianStructure):
  _pack_ = 1
  _fields_ = [
      ("headerVersion", ctypes.c_uint32),
      ("magic", ctypes.c_uint32),
      ("appId", ctypes.c_uint64),
      ("appVersion", ctypes.c_uint32),
      ("flags", ctypes.c_uint32),
      ("hwHubType", ctypes.c_uint64),
      ("targetChreApiMajorVersion", ctypes.c_uint8),
      ("targetChreApiMinorVersion", ctypes.c_uint8),
      ("reserved", ctypes.c_uint8 * 6),
  ]


def _find_elf_offset(file_path: Path) -> int | None:
  """Searches for the ELF magic number and returns its offset."""
  elf_magic = b"\x7fELF"
  # Search within the first 64KB for the header, checking at 1KB intervals
  # as that's the usual alignment of the authentication header.
  search_limit = 65536
  step_size = 1024
  start_offset = 40 if file_path.name.endswith(".napp") else 0

  try:
    with open(file_path, "rb") as f:
      data = f.read(search_limit)
      for offset in range(start_offset, len(data), step_size):
        if data.startswith(elf_magic, offset):
          return offset
  except IOError:
    return None
  return None


def get_padded_mem_size(file_path: Path) -> int | None:
  """Reads an ELF file's program headers and calculates the total padded memory size."""
  reader = os.environ.get("CHRE_TARGET_ELF_READER", "readelf")

  cmd = [reader, "-l", str(file_path)]
  try:
    result = subprocess.run(
        cmd,
        stdout=subprocess.PIPE,
        stderr=subprocess.DEVNULL,
        text=True,
        check=False,
    )

    if result.returncode != 0:
      # This handles cases where the file is not a valid ELF file.
      return None

    total = 0
    for line in result.stdout.splitlines():
      if "LOAD" in line:
        parts = line.split()
        if len(parts) < 6:
          continue

        try:
          # readelf output is in hex.
          memsize = int(parts[5], 16)
          align = int(parts[-1], 16)

          # Calculate the size padded up to the next multiple of Align.
          # This is the integer-only "round up to next multiple" formula.
          quotient = (memsize + align - 1) // align
          padded = align * quotient
          total += padded
        except (ValueError, IndexError):
          # Ignore lines that are malformed
          continue

    return total if total > 0 else None

  except Exception as e:
    print(f"Error running {reader}: {e}", file=sys.stderr)
    return None


def _get_elf_class_and_arch(file_path: Path) -> tuple[str, str] | None:
  """Returns a tuple containing (class, arch) types for an ELF file."""
  reader = os.environ.get("CHRE_TARGET_ELF_READER", "readelf")
  cmd = [reader, "-h", str(file_path)]
  file_class, file_arch = None, None
  result = subprocess.run(
      cmd,
      stdout=subprocess.PIPE,
      text=True,
      check=False,
      stderr=subprocess.DEVNULL,
  )
  if result.returncode != 0:
    return None
  for line in result.stdout.splitlines():
    if "Class:" in line:
      file_class = line.split(":")[1].strip()
      continue
    if "Machine:" in line:
      file_arch = line.split(":")[1].strip()
      continue
  return file_class, file_arch


def _get_symbol(file_path: Path, symbol_name: str) -> dict | None:
  """Finds a symbol in an ELF file and returns its details."""
  reader = os.environ.get("CHRE_TARGET_ELF_READER", "readelf")
  cmd = [reader, "-sW", str(file_path)]
  try:
    result = subprocess.run(
        cmd,
        stdout=subprocess.PIPE,
        text=True,
        check=False,
        stderr=subprocess.DEVNULL,
    )
    if result.returncode != 0:
      return None

    for line in result.stdout.splitlines():
      parts = line.split()
      if len(parts) > 7 and parts[-1] == symbol_name:
        return {
            "value": int(parts[1], 16),
            "size": int(parts[2]),
            "section": parts[6],
        }
  except Exception:
    return None
  return None


def _get_sections(file_path: Path) -> dict | None:
  """Gets all section headers from an ELF file."""
  reader = os.environ.get("CHRE_TARGET_ELF_READER", "readelf")
  cmd = [reader, "-SW", str(file_path)]
  try:
    result = subprocess.run(
        cmd,
        stdout=subprocess.PIPE,
        text=True,
        check=False,
        stderr=subprocess.DEVNULL,
    )
    if result.returncode != 0:
      return None

    sections = {}
    section_header_re = re.compile(
        r"\[\s*(\d+)]\s+\S+\s+\S+\s+([0-9a-f]+)\s+([0-9a-f]+)\s+([0-9a-f]+)"
    )
    for line in result.stdout.splitlines():
      match = section_header_re.match(line.strip())
      if match:
        groups = match.groups()
        index = groups[0]
        sections[index] = {
            "addr": int(groups[1], 16),
            "offset": int(groups[2], 16),
            "size": int(groups[3], 16),
        }
  except Exception:
    return None
  return sections


def _get_file_offset_of_vaddr(vaddr: int, sections: dict) -> int | None:
  """Finds the offset of the file for a given virtual address."""
  if vaddr == 0:
    return 0

  for sec in sections.values():
    if sec["addr"] <= vaddr < sec["addr"] + sec["size"]:
      return sec["offset"] + (vaddr - sec["addr"])
  print(
      f"Warning: Could not find section for vaddr 0x{vaddr:x}", file=sys.stderr
  )
  return None


def _read_uint32_at_vaddr(f, vaddr: int, sections: dict) -> int | None:
  """Reads a little-endian unsigned 32-bit integer from a file at a given virtual address."""
  offset = _get_file_offset_of_vaddr(vaddr, sections)
  f.seek(offset)
  try:
    data = f.read(4)
    if len(data) < 4:
      print(
          f"Warning: Could not read 4 bytes at offset {offset}", file=sys.stderr
      )
      return None
  except IOError as e:
    print(
        f"Warning: IOError reading 4 bytes at offset {offset}: {e}",
        file=sys.stderr,
    )
    return None
  return struct.unpack("<I", data)[0]


def _read_string_at_vaddr(f, vaddr: int, sections: dict) -> str:
  """Reads a null-terminated string from a file at a given virtual address."""
  offset = _get_file_offset_of_vaddr(vaddr, sections)
  f.seek(offset)

  byte_list = []
  while True:
    byte = f.read(1)
    if not byte or byte == b"\0":
      break
    byte_list.append(byte)

  return b"".join(byte_list).decode("utf-8", "ignore")


def _get_relocations(file_path: Path) -> list | None:
  """Gets all dynamic relocations from an ELF file."""
  reader = os.environ.get("CHRE_TARGET_ELF_READER", "readelf")
  cmd = [reader, "-rW", str(file_path)]
  try:
    result = subprocess.run(
        cmd,
        stdout=subprocess.PIPE,
        text=True,
        check=False,
        stderr=subprocess.DEVNULL,
    )
    if result.returncode != 0:
      return None

    relocations = []
    # Regex to capture Offset, Info, Type, and Addend (if present)
    # Example .rel.dyn line:
    # 00000000  00000000 R_ARM_NONE        00000000
    # Example .rela.dyn line:
    # 00000000  00000000 R_RISCV_NONE      00000000
    reloc_re = re.compile(r"^([0-9a-f]+)\s+([0-9a-f]+)\s+(\S+)\s+([0-9a-f]+)?")
    in_reloc_section = False
    for line in result.stdout.splitlines():
      if (
          "Relocation section '.rela.dyn'" in line
          or "Relocation section '.rel.dyn'" in line
      ):
        in_reloc_section = True
        continue
      if not in_reloc_section or not line.strip():
        continue
      if line.startswith("Offset") or line.startswith(
          "There are no relocations"
      ):
        continue

      match = reloc_re.match(line)
      if match:
        groups = match.groups()
        offset = int(groups[0], 16)
        # info = int(groups[1], 16)
        reloc_type = groups[2]
        addend = int(groups[3], 16) if groups[3] else 0
        relocations.append({
            "offset": offset,
            "type": reloc_type,
            "addend": addend,
        })
  except Exception as e:
    print(f"Error parsing relocations: {e}", file=sys.stderr)
    return None
  return relocations


def _apply_relocation(
    f,
    vaddr: int,
    symbol_vaddr: int,
    field_offset: int,
    relocations: list,
    machine: str,
    sections: dict,
) -> int:
  """Applies dynamic relocation to a virtual address."""
  if not relocations:
    return vaddr

  target_vaddr = symbol_vaddr + field_offset

  for reloc in relocations:
    if reloc["offset"] == target_vaddr:
      if machine == "ARM" and reloc["type"] == "R_ARM_RELATIVE":
        # For ARM, the value at the offset is the absolute address.
        relocated_vaddr = _read_uint32_at_vaddr(f, reloc["offset"], sections)
        return relocated_vaddr if relocated_vaddr is not None else vaddr
      elif machine == "RISC-V" and reloc["type"] == "R_RISCV_RELATIVE":
        # For RISC-V, the addend is the absolute address.
        return reloc["addend"]
      else:
        # Ignore the other relocation types for now.
        pass

  return vaddr


def get_chre_nanoapp_info(file_path: Path) -> dict | None:
  """Parses the chreNslNanoappInfo struct from a nanoapp .so file."""
  symbol_name = "_chreNslDsoNanoappInfo"
  symbol = _get_symbol(file_path, symbol_name)
  if not symbol or symbol["section"] == "UND":
    return None

  sections = _get_sections(file_path)
  if not sections:
    return None

  symbol_section_info = sections.get(symbol["section"])
  if not symbol_section_info:
    return None

  elf_class, machine = _get_elf_class_and_arch(file_path)
  if elf_class != "ELF32":
    return None
  relocations = _get_relocations(file_path)

  symbol_vaddr = symbol["value"]
  symbol_offset = symbol_section_info["offset"] + (
      symbol_vaddr - symbol_section_info["addr"]
  )

  try:
    with open(file_path, "rb") as f:
      f.seek(symbol_offset)
      nanoapp_info_struct_data = f.read(symbol["size"])

      # Smallest struct size is at least past the magic and version
      if len(nanoapp_info_struct_data) < 8:
        print(
            f"Warning: nanoapp_info_struct_data too small for {file_path.name}",
            file=sys.stderr,
        )
        return None

      info_struct = ChreNslNanoappInfo()
      ctypes.memmove(
          ctypes.addressof(info_struct),
          nanoapp_info_struct_data,
          len(nanoapp_info_struct_data),
      )

      vendor_vaddr = _apply_relocation(
          f,
          info_struct.vendor,
          symbol_vaddr,
          ChreNslNanoappInfo.vendor.offset,
          relocations,
          machine,
          sections,
      )
      name_vaddr = _apply_relocation(
          f,
          info_struct.name,
          symbol_vaddr,
          ChreNslNanoappInfo.name.offset,
          relocations,
          machine,
          sections,
      )
      app_version_string_vaddr = _apply_relocation(
          f,
          info_struct.appVersionString,
          symbol_vaddr,
          ChreNslNanoappInfo.appVersionString.offset,
          relocations,
          machine,
          sections,
      )

      info = {
          "magic": info_struct.magic,
          "structMinorVersion": info_struct.structMinorVersion,
          "isSystemNanoapp": bool(info_struct.flags.isSystemNanoapp),
          "isTcmNanoapp": bool(info_struct.flags.isTcmNanoapp),
          "targetApiVersion": info_struct.targetApiVersion,
          "vendor": _read_string_at_vaddr(f, vendor_vaddr, sections),
          "name": _read_string_at_vaddr(f, name_vaddr, sections),
          "appId": info_struct.appId,
          "appVersion": info_struct.appVersion,
          "appVersionString": _read_string_at_vaddr(
              f, app_version_string_vaddr, sections
          ),
          "appPermissions": 0,
          "minChreApiVersion": 0,
          "requestedThreadPriority": 0,
      }

      if info["structMinorVersion"] >= 3:
        info["appPermissions"] = info_struct.appPermissions
      if info["structMinorVersion"] >= 4:
        info["minChreApiVersion"] = info_struct.minChreApiVersion
        info["requestedThreadPriority"] = info_struct.requestedThreadPriority

      return info

  except (IOError, struct.error, KeyError) as e:
    print(
        f"Warning: Could not parse nanoapp info for {file_path.name}: {e}",
        file=sys.stderr,
    )
    return None


def process_files(files_to_process: list[Path]):
  """Main function to find files, collect data, sort, and print results."""
  # --- Group Files ---
  grouped_files = {}
  for file_path in files_to_process:
    name = file_path.name
    if name.endswith(".napp"):
      grouped_files[name] = {"napp": file_path}
    elif name.endswith(".so"):
      base = name[:-3]
      grouped_files.setdefault(base, {})["so"] = file_path
    elif name.endswith(".napp_header"):
      base = name[:-12]
      grouped_files.setdefault(base, {})["napp_header"] = file_path

  # --- Data Collection ---
  file_data = []
  total_size = 0
  total_padded_size = 0

  for base_name, files in grouped_files.items():
    if "napp" in files:
      filename = files["napp"].name
    elif "so" in files and "napp_header" in files:
      filename = base_name
    elif "so" in files:
      filename = files["so"].name
    else:
      filename = files["napp_header"].name

    size = sum(f.stat().st_size for f in files.values())

    padded_size = None
    nanoapp_info = None
    header = None

    header_file = files.get("napp") or files.get("napp_header")
    if header_file:
      try:
        with open(header_file, "rb") as f:
          header_data = f.read(ctypes.sizeof(NanoAppBinaryHeader))
          if len(header_data) == ctypes.sizeof(NanoAppBinaryHeader):
            header = NanoAppBinaryHeader.from_buffer_copy(header_data)
      except IOError:
        pass

    is_signed = "No"
    elf_file = files.get("napp") or files.get("so")

    if elf_file:
      elf_offset = _find_elf_offset(elf_file)
      if elf_offset is not None:
        sig_len = (
            elf_offset - 40
            if elf_file.name.endswith(".napp") and elf_offset >= 40
            else elf_offset
        )
        if sig_len > 0:
          if sig_len % 1024 == 0:
            is_signed = f"Yes ({sig_len // 1024}k)"
          else:
            is_signed = f"Yes ({sig_len}B)"
        else:
          is_signed = "No"

        if elf_offset > 0:
          with tempfile.NamedTemporaryFile(
              delete=True, prefix="napp_xray_"
          ) as temp_elf:
            with open(elf_file, "rb") as original_file:
              original_file.seek(elf_offset)
              temp_elf.write(original_file.read())
            temp_elf.flush()
            analysis_path = Path(temp_elf.name)
            padded_size = get_padded_mem_size(analysis_path)
            nanoapp_info = get_chre_nanoapp_info(analysis_path)
        else:
          padded_size = get_padded_mem_size(elf_file)
          nanoapp_info = get_chre_nanoapp_info(elf_file)
    elif "napp_header" in files:
      header_size = files["napp_header"].stat().st_size
      if header_size > 40:
        sig_len = header_size - 40
        if sig_len % 1024 == 0:
          is_signed = f"Yes ({sig_len // 1024}k)"
        else:
          is_signed = f"Yes ({sig_len}B)"

    if padded_size is not None:
      total_padded_size += padded_size

    platform_id = " - "
    app_id = " - "
    app_version = " - "

    if header:
      platform_id = f"0x{header.hwHubType:016x}"
      app_id = f"0x{header.appId:x}"
      v_patch = header.appVersion & 0xFFFF
      v_minor = (header.appVersion >> 16) & 0xFF
      v_major = (header.appVersion >> 24) & 0xFF
      app_version = f"{v_major}.{v_minor}.{v_patch}"

    if nanoapp_info:
      if nanoapp_info.get("appId") is not None:
        app_id = f"0x{nanoapp_info.get('appId'):x}"
      if nanoapp_info.get("appVersion") is not None:
        app_version = f"{nanoapp_info.get('appVersion')}"

    file_data.append({
        "name": filename,
        "size": size,
        "padded": padded_size,
        "is_signed": is_signed,
        "nanoapp_name": (
            nanoapp_info.get("name", " - ") if nanoapp_info else " - "
        ),
        "nanoapp_vendor": (
            nanoapp_info.get("vendor", " - ") if nanoapp_info else " - "
        ),
        "nanoapp_app_id": app_id,
        "platform_id": platform_id,
        "nanoapp_app_version": app_version,
        "nanoapp_is_system": (
            "Yes"
            if nanoapp_info and nanoapp_info.get("isSystemNanoapp")
            else ("No" if nanoapp_info else " - ")
        ),
        "nanoapp_is_tcm": (
            "Yes"
            if nanoapp_info and nanoapp_info.get("isTcmNanoapp")
            else ("No" if nanoapp_info else " - ")
        ),
    })
    total_size += size

  file_count = len(file_data)

  # --- Sort the collected data ---
  def sort_key(f):
    return f["name"]

  sorted_files = sorted(file_data, key=sort_key)

  # --- Pre-calculate column widths from sorted data for alignment ---
  has_header = any(f["platform_id"] != " - " for f in sorted_files)

  header1 = "Filename"
  header2 = "Size (bytes)"
  header3 = "Padded memsize (bytes)"
  header4 = "Signed"
  header5 = "Name"
  header6 = "Vendor"
  header7 = "App ID"
  header_platform_id = "Platform ID"
  header8 = "App Version"
  header9 = "System"
  header10 = "TCM"
  total_label = f"Total ({file_count} files) :"

  # Convert all data to strings for width calculation
  col_data_str = []
  for f in sorted_files:
    col_data_str.append({
        "name": f["name"],
        "size": str(f["size"]),
        "pad": str(f["padded"]) if f["padded"] is not None else " - ",
        "is_signed": f["is_signed"],
        "nanoapp_name": f["nanoapp_name"],
        "nanoapp_vendor": f["nanoapp_vendor"],
        "nanoapp_app_id": f["nanoapp_app_id"],
        "platform_id": f["platform_id"],
        "nanoapp_app_version": f["nanoapp_app_version"],
        "nanoapp_is_system": f["nanoapp_is_system"],
        "nanoapp_is_tcm": f["nanoapp_is_tcm"],
    })

  # Find the max width for each column, including headers and total row
  max_name_len = max(
      [len(d["name"]) for d in col_data_str] + [len(header1), len(total_label)]
  )
  max_size_len = max(
      [len(d["size"]) for d in col_data_str]
      + [len(header2), len(str(total_size))]
  )
  max_pad_len = max(
      [len(d["pad"]) for d in col_data_str]
      + [len(header3), len(str(total_padded_size))]
  )
  max_is_signed_len = max(
      [len(d["is_signed"]) for d in col_data_str] + [len(header4)]
  )
  max_nanoapp_name_len = max(
      [len(d["nanoapp_name"]) for d in col_data_str] + [len(header5)]
  )
  max_nanoapp_vendor_len = max(
      [len(d["nanoapp_vendor"]) for d in col_data_str] + [len(header6)]
  )
  max_nanoapp_app_id_len = max(
      [len(d["nanoapp_app_id"]) for d in col_data_str] + [len(header7)]
  )
  max_platform_id_len = max(
      [len(d["platform_id"]) for d in col_data_str] + [len(header_platform_id)]
  )
  max_nanoapp_app_version_len = max(
      [len(d["nanoapp_app_version"]) for d in col_data_str] + [len(header8)]
  )
  max_nanoapp_is_system_len = max(
      [len(d["nanoapp_is_system"]) for d in col_data_str] + [len(header9)]
  )
  max_nanoapp_is_tcm_len = max(
      [len(d["nanoapp_is_tcm"]) for d in col_data_str] + [len(header10)]
  )

  # Define column widths and formats
  columns_width = [
      max_name_len + 2,
      max(len(header2), max_size_len),
      max(len(header3), max_pad_len),
      max(len(header4), max_is_signed_len),
      max(len(header5), max_nanoapp_name_len),
      max(len(header6), max_nanoapp_vendor_len),
      max(len(header7), max_nanoapp_app_id_len),
  ]
  if has_header:
    columns_width.append(max(len(header_platform_id), max_platform_id_len))
  columns_width.extend([
      max(len(header8), max_nanoapp_app_version_len),
      max(len(header9), max_nanoapp_is_system_len),
      max(len(header10), max_nanoapp_is_tcm_len),
  ])

  row_fmt = "  ".join(f"{{:>{width}}}" for width in columns_width)

  total_width = sum(columns_width) + 2 * (len(columns_width) - 1)

  separator = "-" * total_width

  # --- Print Headers ---
  headers = [
      header1,
      header2,
      header3,
      header4,
      header5,
      header6,
      header7,
  ]
  if has_header:
    headers.append(header_platform_id)
  headers.extend([
      header8,
      header9,
      header10,
  ])
  print("\n" + row_fmt.format(*headers))
  print(separator)

  # --- Print Sorted Data ---
  for i, d_str in enumerate(col_data_str):
    row_data = [
        d_str["name"],
        d_str["size"],
        d_str["pad"],
        d_str["is_signed"],
        d_str["nanoapp_name"],
        d_str["nanoapp_vendor"],
        d_str["nanoapp_app_id"],
    ]
    if has_header:
      row_data.append(d_str["platform_id"])
    row_data.extend([
        d_str["nanoapp_app_version"],
        d_str["nanoapp_is_system"],
        d_str["nanoapp_is_tcm"],
    ])
    print(row_fmt.format(*row_data))

  # --- Print Totals ---
  if file_count > 1:
    print(separator)
    total_row = [
        total_label,
        total_size,
        total_padded_size if total_padded_size > 0 else " - ",
        "",  # Empty for is_signed total
        "",  # Empty for nanoapp name total
        "",  # Empty for nanoapp vendor total
        "",  # Empty for nanoapp app ID total
    ]
    if has_header:
      total_row.append("")  # Empty for platform ID total
    total_row.extend([
        "",  # Empty for nanoapp app version total
        "",  # Empty for nanoapp is_system total
        "",  # Empty for nanoapp is_tcm total
    ])
    print(row_fmt.format(*total_row))
  print()


def main():
  """Parses command-line arguments and runs the processing function."""
  parser = argparse.ArgumentParser(
      description=(
          "Extract size and general nanoapp info for CHRE nanoapp .so, .napp,"
          " or .napp_header files."
      ),
      epilog=(
          "This script analyzes CHRE nanoapp ELF files to provide size and"
          " metadata."
      ),
  )
  parser.add_argument(
      "path_or_file", help="The directory or file name to analyze."
  )
  args = parser.parse_args()

  input_path = Path(args.path_or_file)
  if not input_path.exists():
    print(f"Error: Path/File does not exist: {input_path}", file=sys.stderr)
    sys.exit(1)

  files_to_process = []
  if input_path.is_dir():
    for pattern in ("*.so", "*.napp", "*.napp_header"):
      files_to_process.extend(sorted(list(input_path.glob(pattern))))
  elif input_path.is_file():
    if (
        input_path.name.endswith(".so")
        or input_path.name.endswith(".napp")
        or input_path.name.endswith(".napp_header")
    ):
      files_to_process.append(input_path)

  if not files_to_process:
    print(
        "Error: No valid .so, .napp, or .napp_header file(s) found. Input"
        f" path/file: `{input_path}`",
        file=sys.stderr,
    )
    sys.exit(1)

  process_files(files_to_process)


if __name__ == "__main__":
  main()
