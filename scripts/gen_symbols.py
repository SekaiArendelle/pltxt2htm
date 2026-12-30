#!/usr/bin/env python3
"""Generate external API declarations and MSVC import-symbol aliases."""

from __future__ import annotations

import argparse
import concurrent.futures
import dataclasses
import os
import pathlib
import re
import shutil
import subprocess
from typing import Literal

ROOT = pathlib.Path(__file__).resolve().parents[1]
SYS_ROOT = ROOT / "include" / "pltxt2htm" / "sys"
# Freestanding <cstddef>/<cstdint> shims for the cross-target symbol probes.
PROBE_HEADERS = ROOT / "scripts" / "probe_headers"


@dataclasses.dataclass(frozen=True)
class Symbol:
    export_name: str
    return_type: str
    parameters: tuple[str, ...]
    nodiscard: bool = False
    noreturn: bool = False
    calling_convention: Literal["stdcall", "cdecl"] = "stdcall"


@dataclasses.dataclass(frozen=True)
class Library:
    api: str
    name: str
    namespace: str
    definitions_header: str
    symbols: tuple[Symbol, ...]


LIBRARIES = (
    Library(
        api="libpy",
        name="libpy",
        namespace="pltxt2htm::sys_libpy",
        definitions_header="libpy/definitions.hh",
        symbols=(
            # CPython through 3.12 declares char**, but only reads the keywords.
            # Use the ordinary export, not the SizeT variant for '#' formats.
            Symbol(
                "PyArg_ParseTupleAndKeywords",
                "int",
                ("PyObject*", "PyObject*", "char const*", "char const* const*", "..."),
                nodiscard=True,
                calling_convention="cdecl",
            ),
            Symbol(
                "PyUnicode_FromString",
                "PyObject*",
                ("char const*",),
                nodiscard=True,
                calling_convention="cdecl",
            ),
        ),
    ),
    Library(
        api="nt",
        name="ntdll",
        namespace="pltxt2htm::sys_nt",
        definitions_header="nt/definitions.hh",
        symbols=(
            Symbol(
                "RtlCaptureStackBackTrace",
                "Ushort",
                ("Ulong", "Ulong", "void**", "Ulong*"),
                nodiscard=True,
            ),
            Symbol(
                "RtlTryAcquireSRWLockExclusive",
                "Boolean",
                ("SrwLock*",),
                nodiscard=True,
            ),
            Symbol(
                "RtlAcquireSRWLockExclusive",
                "void",
                ("SrwLock*",),
            ),
            Symbol(
                "RtlReleaseSRWLockExclusive",
                "void",
                ("SrwLock*",),
            ),
            Symbol(
                "NtDuplicateObject",
                "NtStatus",
                ("Handle", "Handle", "Handle", "Handle*", "Ulong", "Ulong", "Ulong"),
                nodiscard=True,
            ),
            Symbol(
                "ZwDuplicateObject",
                "NtStatus",
                ("Handle", "Handle", "Handle", "Handle *", "Ulong", "Ulong", "Ulong"),
                nodiscard=True,
            ),
            Symbol(
                "NtClose",
                "NtStatus",
                ("Handle",),
                nodiscard=True,
            ),
            Symbol(
                "ZwClose",
                "NtStatus",
                ("Handle",),
                nodiscard=True,
            ),
            Symbol(
                "RtlNtStatusToDosError",
                "Ulong",
                ("Ulong",),
                nodiscard=True,
            ),
            Symbol(
                "NtCreateFile",
                "NtStatus",
                (
                    "Handle *",
                    "Ulong",
                    "ObjectAttributes const *",
                    "IoStatusBlock *",
                    "Long64 *",
                    "Ulong",
                    "Ulong",
                    "Ulong",
                    "Ulong",
                    "void *",
                    "Ulong",
                ),
                nodiscard=True,
            ),
            Symbol(
                "ZwCreateFile",
                "NtStatus",
                (
                    "Handle *",
                    "Ulong",
                    "ObjectAttributes const *",
                    "IoStatusBlock *",
                    "Long64 *",
                    "Ulong",
                    "Ulong",
                    "Ulong",
                    "Ulong",
                    "void *",
                    "Ulong",
                ),
                nodiscard=True,
            ),
            Symbol(
                "NtCreateSection",
                "NtStatus",
                (
                    "Handle *",
                    "Ulong",
                    "ObjectAttributes const *",
                    "Long64 *",
                    "Ulong",
                    "Ulong",
                    "Handle",
                ),
                nodiscard=True,
            ),
            Symbol(
                "ZwCreateSection",
                "NtStatus",
                (
                    "Handle *",
                    "Ulong",
                    "ObjectAttributes const *",
                    "Long64 *",
                    "Ulong",
                    "Ulong",
                    "Handle",
                ),
                nodiscard=True,
            ),
            Symbol(
                "NtQueryInformationProcess",
                "NtStatus",
                ("Handle", "ProcessInformationClass", "void *", "Ulong", "Ulong *"),
                nodiscard=True,
            ),
            Symbol(
                "ZwQueryInformationProcess",
                "NtStatus",
                ("Handle", "ProcessInformationClass", "void *", "Ulong", "Ulong *"),
                nodiscard=True,
            ),
            Symbol(
                "NtWriteFile",
                "NtStatus",
                (
                    "Handle",
                    "Handle",
                    "IoApcRoutine",
                    "void *",
                    "IoStatusBlock *",
                    "void const *",
                    "Ulong",
                    "Long64 *",
                    "Ulong *",
                ),
                nodiscard=True,
            ),
            Symbol(
                "ZwWriteFile",
                "NtStatus",
                (
                    "Handle",
                    "Handle",
                    "IoApcRoutine",
                    "void *",
                    "IoStatusBlock *",
                    "void const *",
                    "Ulong",
                    "Long64 *",
                    "Ulong *",
                ),
                nodiscard=True,
            ),
            Symbol(
                "NtReadFile",
                "NtStatus",
                (
                    "Handle",
                    "Handle",
                    "IoApcRoutine",
                    "void *",
                    "IoStatusBlock *",
                    "void *",
                    "Ulong",
                    "Long64 *",
                    "Ulong *",
                ),
                nodiscard=True,
            ),
            Symbol(
                "ZwReadFile",
                "NtStatus",
                (
                    "Handle",
                    "Handle",
                    "IoApcRoutine",
                    "void *",
                    "IoStatusBlock *",
                    "void *",
                    "Ulong",
                    "Long64 *",
                    "Ulong *",
                ),
                nodiscard=True,
            ),
            Symbol(
                "NtQueryObject",
                "NtStatus",
                ("Handle", "ObjectInformationClass", "void *", "Ulong", "Ulong *"),
                nodiscard=True,
            ),
            Symbol(
                "ZwQueryObject",
                "NtStatus",
                ("Handle", "ObjectInformationClass", "void *", "Ulong", "Ulong *"),
                nodiscard=True,
            ),
            Symbol(
                "NtQueryDirectoryFile",
                "NtStatus",
                (
                    "Handle",
                    "Handle",
                    "IoApcRoutine",
                    "void *",
                    "IoStatusBlock *",
                    "void *",
                    "Ulong",
                    "FileInformationClass",
                    "Boolean",
                    "UnicodeString *",
                    "Boolean",
                ),
                nodiscard=True,
            ),
            Symbol(
                "ZwQueryDirectoryFile",
                "NtStatus",
                (
                    "Handle",
                    "Handle",
                    "IoApcRoutine",
                    "void *",
                    "IoStatusBlock *",
                    "void *",
                    "Ulong",
                    "FileInformationClass",
                    "Boolean",
                    "UnicodeString *",
                    "Boolean",
                ),
                nodiscard=True,
            ),
            Symbol(
                "NtQuerySection",
                "NtStatus",
                (
                    "Handle",
                    "SectionInformationClass",
                    "void *",
                    "::std::size_t",
                    "::std::size_t *",
                ),
                nodiscard=True,
            ),
            Symbol(
                "ZwQuerySection",
                "NtStatus",
                (
                    "Handle",
                    "SectionInformationClass",
                    "void *",
                    "::std::size_t",
                    "::std::size_t *",
                ),
                nodiscard=True,
            ),
            Symbol(
                "NtQueryInformationFile",
                "NtStatus",
                (
                    "Handle",
                    "IoStatusBlock *",
                    "void *",
                    "Ulong",
                    "FileInformationClass",
                ),
                nodiscard=True,
            ),
            Symbol(
                "ZwQueryInformationFile",
                "NtStatus",
                (
                    "Handle",
                    "IoStatusBlock *",
                    "void *",
                    "Ulong",
                    "FileInformationClass",
                ),
                nodiscard=True,
            ),
            Symbol(
                "NtSetInformationFile",
                "NtStatus",
                (
                    "Handle",
                    "IoStatusBlock *",
                    "void *",
                    "Ulong",
                    "FileInformationClass",
                ),
                nodiscard=True,
            ),
            Symbol(
                "ZwSetInformationFile",
                "NtStatus",
                (
                    "Handle",
                    "IoStatusBlock *",
                    "void *",
                    "Ulong",
                    "FileInformationClass",
                ),
                nodiscard=True,
            ),
            Symbol(
                "NtWaitForSingleObject",
                "NtStatus",
                ("Handle", "Boolean", "Long64 *"),
                nodiscard=True,
            ),
            Symbol(
                "ZwWaitForSingleObject",
                "NtStatus",
                ("Handle", "Boolean", "Long64 *"),
                nodiscard=True,
            ),
            Symbol(
                "NtWaitForMultipleObjects",
                "NtStatus",
                ("Ulong", "Handle const *", "WaitType", "Boolean", "Long64 *"),
                nodiscard=True,
            ),
            Symbol(
                "ZwWaitForMultipleObjects",
                "NtStatus",
                ("Ulong", "Handle const *", "WaitType", "Boolean", "Long64 *"),
                nodiscard=True,
            ),
            Symbol(
                "NtSetSystemTime",
                "NtStatus",
                ("Long64 *", "Long64 *"),
                nodiscard=True,
            ),
            Symbol(
                "ZwSetSystemTime",
                "NtStatus",
                ("Long64 *", "Long64 *"),
                nodiscard=True,
            ),
            Symbol(
                "NtCreateProcess",
                "NtStatus",
                (
                    "Handle *",
                    "Ulong",
                    "ObjectAttributes const *",
                    "Handle",
                    "Boolean",
                    "Handle",
                    "Handle",
                    "Handle",
                ),
                nodiscard=True,
            ),
            Symbol(
                "ZwCreateProcess",
                "NtStatus",
                (
                    "Handle *",
                    "Ulong",
                    "ObjectAttributes const *",
                    "Handle",
                    "Boolean",
                    "Handle",
                    "Handle",
                    "Handle",
                ),
                nodiscard=True,
            ),
            Symbol(
                "RtlDosPathNameToNtPathName_U",
                "Boolean",
                (
                    "char16_t const *",
                    "UnicodeString *",
                    "char16_t **",
                    "RtlRelativeNameU *",
                ),
                nodiscard=True,
            ),
            Symbol(
                "RtlDosPathNameToNtPathName_U_WithStatus",
                "NtStatus",
                (
                    "char16_t const *",
                    "UnicodeString *",
                    "char16_t **",
                    "RtlRelativeNameU *",
                ),
                nodiscard=True,
            ),
            Symbol(
                "RtlNtPathNameToDosPathName",
                "NtStatus",
                ("Ulong", "RtlUnicodeStringBuffer *", "Ulong *", "char16_t **"),
                nodiscard=True,
            ),
            Symbol(
                "RtlFreeUnicodeString",
                "void",
                ("UnicodeString *",),
            ),
            Symbol(
                "RtlInitializeCriticalSection",
                "NtStatus",
                ("void *",),
                nodiscard=True,
            ),
            Symbol(
                "RtlEnterCriticalSection",
                "NtStatus",
                ("void *",),
                nodiscard=True,
            ),
            Symbol(
                "RtlTryEnterCriticalSection",
                "Ulong",
                ("void *",),
                nodiscard=True,
            ),
            Symbol(
                "RtlLeaveCriticalSection",
                "NtStatus",
                ("void *",),
                nodiscard=True,
            ),
            Symbol(
                "RtlDeleteCriticalSection",
                "NtStatus",
                ("void *",),
                nodiscard=True,
            ),
            Symbol(
                "RtlCreateUserThread",
                "NtStatus",
                (
                    "Handle",
                    "void *",
                    "Boolean",
                    "Ulong",
                    "::std::size_t",
                    "::std::size_t",
                    "UserThreadStartRoutine",
                    "void *",
                    "Handle *",
                    "ClientId *",
                ),
                nodiscard=True,
            ),
            Symbol(
                "NtResumeThread",
                "NtStatus",
                ("Handle", "Ulong *"),
                nodiscard=True,
            ),
            Symbol(
                "ZwResumeThread",
                "NtStatus",
                ("Handle", "Ulong *"),
                nodiscard=True,
            ),
            Symbol(
                "NtLockFile",
                "NtStatus",
                (
                    "Handle",
                    "Handle",
                    "IoApcRoutine",
                    "void *",
                    "IoStatusBlock *",
                    "Long64 *",
                    "Long64 *",
                    "Ulong",
                    "Boolean",
                    "Boolean",
                ),
                nodiscard=True,
            ),
            Symbol(
                "ZwLockFile",
                "NtStatus",
                (
                    "Handle",
                    "Handle",
                    "IoApcRoutine",
                    "void *",
                    "IoStatusBlock *",
                    "Long64 *",
                    "Long64 *",
                    "Ulong",
                    "Boolean",
                    "Boolean",
                ),
                nodiscard=True,
            ),
            Symbol(
                "NtUnlockFile",
                "NtStatus",
                ("Handle", "IoStatusBlock *", "Long64 *", "Long64 *", "Ulong"),
                nodiscard=True,
            ),
            Symbol(
                "ZwUnlockFile",
                "NtStatus",
                ("Handle", "IoStatusBlock *", "Long64 *", "Long64 *", "Ulong"),
                nodiscard=True,
            ),
            Symbol(
                "NtFlushBuffersFile",
                "NtStatus",
                ("Handle", "IoStatusBlock *"),
                nodiscard=True,
            ),
            Symbol(
                "ZwFlushBuffersFile",
                "NtStatus",
                ("Handle", "IoStatusBlock *"),
                nodiscard=True,
            ),
            Symbol(
                "NtFlushBuffersFileEx",
                "NtStatus",
                ("Handle", "Ulong", "void *", "Ulong", "IoStatusBlock *"),
                nodiscard=True,
            ),
            Symbol(
                "ZwFlushBuffersFileEx",
                "NtStatus",
                ("Handle", "Ulong", "void *", "Ulong", "IoStatusBlock *"),
                nodiscard=True,
            ),
            Symbol(
                "DbgPrint",
                "Ulong",
                ("char const *", "..."),
                nodiscard=True,
                calling_convention="cdecl",
            ),
            Symbol(
                "DbgPrintEx",
                "Ulong",
                ("Ulong", "Ulong", "char const *", "..."),
                nodiscard=True,
                calling_convention="cdecl",
            ),
            Symbol(
                "RtlCreateProcessParameters",
                "NtStatus",
                (
                    "RtlUserProcessParameters **",
                    "UnicodeString const *",
                    "UnicodeString const *",
                    "UnicodeString const *",
                    "UnicodeString const *",
                    "void *",
                    "UnicodeString const *",
                    "UnicodeString const *",
                    "UnicodeString const *",
                    "UnicodeString const *",
                ),
                nodiscard=True,
            ),
            Symbol(
                "RtlCreateProcessParametersEx",
                "NtStatus",
                (
                    "RtlUserProcessParameters **",
                    "UnicodeString const *",
                    "UnicodeString const *",
                    "UnicodeString const *",
                    "UnicodeString const *",
                    "void *",
                    "UnicodeString const *",
                    "UnicodeString const *",
                    "UnicodeString const *",
                    "UnicodeString const *",
                    "Ulong",
                ),
                nodiscard=True,
            ),
            Symbol(
                "RtlDestroyProcessParameters",
                "NtStatus",
                ("RtlUserProcessParameters *",),
                nodiscard=True,
            ),
            Symbol(
                "NtCreateUserProcess",
                "NtStatus",
                (
                    "Handle *",
                    "Handle *",
                    "Ulong",
                    "Ulong",
                    "ObjectAttributes const *",
                    "ObjectAttributes const *",
                    "Ulong",
                    "Ulong",
                    "RtlUserProcessParameters *",
                    "PsCreateInfo *",
                    "PsAttributeList *",
                ),
                nodiscard=True,
            ),
            Symbol(
                "ZwCreateUserProcess",
                "NtStatus",
                (
                    "Handle *",
                    "Handle *",
                    "Ulong",
                    "Ulong",
                    "ObjectAttributes const *",
                    "ObjectAttributes const *",
                    "Ulong",
                    "Ulong",
                    "RtlUserProcessParameters *",
                    "PsCreateInfo *",
                    "PsAttributeList *",
                ),
                nodiscard=True,
            ),
            Symbol(
                "NtMapViewOfSection",
                "NtStatus",
                (
                    "Handle",
                    "Handle",
                    "void **",
                    "::std::size_t",
                    "::std::size_t",
                    "Long64 *",
                    "::std::size_t *",
                    "SectionInherit",
                    "Ulong",
                    "Ulong",
                ),
                nodiscard=True,
            ),
            Symbol(
                "ZwMapViewOfSection",
                "NtStatus",
                (
                    "Handle",
                    "Handle",
                    "void **",
                    "::std::size_t",
                    "::std::size_t",
                    "Long64 *",
                    "::std::size_t *",
                    "SectionInherit",
                    "Ulong",
                    "Ulong",
                ),
                nodiscard=True,
            ),
            Symbol(
                "NtUnmapViewOfSection",
                "NtStatus",
                ("Handle", "void *"),
                nodiscard=True,
            ),
            Symbol(
                "ZwUnmapViewOfSection",
                "NtStatus",
                ("Handle", "void *"),
                nodiscard=True,
            ),
            Symbol(
                "NtReadVirtualMemory",
                "NtStatus",
                ("Handle", "void *", "void *", "::std::size_t", "::std::size_t *"),
                nodiscard=True,
            ),
            Symbol(
                "ZwReadVirtualMemory",
                "NtStatus",
                ("Handle", "void *", "void *", "::std::size_t", "::std::size_t *"),
                nodiscard=True,
            ),
            Symbol(
                "NtWriteVirtualMemory",
                "NtStatus",
                ("Handle", "void *", "void *", "::std::size_t", "::std::size_t *"),
                nodiscard=True,
            ),
            Symbol(
                "ZwWriteVirtualMemory",
                "NtStatus",
                ("Handle", "void *", "void *", "::std::size_t", "::std::size_t *"),
                nodiscard=True,
            ),
            Symbol(
                "RtlAcquirePebLock",
                "NtStatus",
                (),
                nodiscard=True,
            ),
            Symbol(
                "RtlReleasePebLock",
                "NtStatus",
                (),
                nodiscard=True,
            ),
            Symbol(
                "NtAllocateVirtualMemory",
                "NtStatus",
                (
                    "Handle",
                    "void **",
                    "::std::size_t",
                    "::std::size_t *",
                    "Ulong",
                    "Ulong",
                ),
                nodiscard=True,
            ),
            Symbol(
                "ZwAllocateVirtualMemory",
                "NtStatus",
                (
                    "Handle",
                    "void **",
                    "::std::size_t",
                    "::std::size_t *",
                    "Ulong",
                    "Ulong",
                ),
                nodiscard=True,
            ),
            Symbol(
                "NtFreeVirtualMemory",
                "NtStatus",
                ("Handle", "void **", "::std::size_t *", "Ulong"),
                nodiscard=True,
            ),
            Symbol(
                "ZwFreeVirtualMemory",
                "NtStatus",
                ("Handle", "void **", "::std::size_t *", "Ulong"),
                nodiscard=True,
            ),
            Symbol(
                "RtlInitUnicodeString",
                "void",
                ("UnicodeString *", "char16_t const *"),
            ),
            Symbol(
                "CsrClientCallServer",
                "NtStatus",
                ("void *", "void *", "Ulong", "Ulong"),
                nodiscard=True,
            ),
            Symbol(
                "NtQuerySystemInformation",
                "NtStatus",
                ("SystemInformationClass", "void *", "Ulong", "Ulong *"),
                nodiscard=True,
            ),
            Symbol(
                "ZwQuerySystemInformation",
                "NtStatus",
                ("SystemInformationClass", "void *", "Ulong", "Ulong *"),
                nodiscard=True,
            ),
            Symbol(
                "NtQueryVolumeInformationFile",
                "NtStatus",
                ("Handle", "IoStatusBlock *", "void *", "Ulong", "FsInformationClass"),
                nodiscard=True,
            ),
            Symbol(
                "ZwQueryVolumeInformationFile",
                "NtStatus",
                ("Handle", "IoStatusBlock *", "void *", "Ulong", "FsInformationClass"),
                nodiscard=True,
            ),
            Symbol(
                "NtFsControlFile",
                "NtStatus",
                (
                    "Handle",
                    "Handle",
                    "IoApcRoutine",
                    "void *",
                    "IoStatusBlock *",
                    "Ulong",
                    "void *",
                    "Ulong",
                    "void *",
                    "Ulong",
                ),
                nodiscard=True,
            ),
            Symbol(
                "ZwFsControlFile",
                "NtStatus",
                (
                    "Handle",
                    "Handle",
                    "IoApcRoutine",
                    "void *",
                    "IoStatusBlock *",
                    "Ulong",
                    "void *",
                    "Ulong",
                    "void *",
                    "Ulong",
                ),
                nodiscard=True,
            ),
            Symbol(
                "NtCreateNamedPipeFile",
                "NtStatus",
                (
                    "Handle *",
                    "Ulong",
                    "ObjectAttributes const *",
                    "IoStatusBlock *",
                    "Ulong",
                    "Ulong",
                    "Ulong",
                    "Ulong",
                    "Ulong",
                    "Ulong",
                    "Ulong",
                    "Ulong",
                    "Ulong",
                    "Long64 *",
                ),
                nodiscard=True,
            ),
            Symbol(
                "ZwCreateNamedPipeFile",
                "NtStatus",
                (
                    "Handle *",
                    "Ulong",
                    "ObjectAttributes const *",
                    "IoStatusBlock *",
                    "Ulong",
                    "Ulong",
                    "Ulong",
                    "Ulong",
                    "Ulong",
                    "Ulong",
                    "Ulong",
                    "Ulong",
                    "Ulong",
                    "Long64 *",
                ),
                nodiscard=True,
            ),
            Symbol(
                "NtQueryPerformanceCounter",
                "NtStatus",
                ("Long64 *", "Long64 *"),
                nodiscard=True,
            ),
            Symbol(
                "ZwQueryPerformanceCounter",
                "NtStatus",
                ("Long64 *", "Long64 *"),
                nodiscard=True,
            ),
            Symbol(
                "RtlGetSystemTimePrecise",
                "Ulong64",
                (),
                nodiscard=True,
            ),
            Symbol(
                "NtQueryInformationThread",
                "NtStatus",
                ("Handle", "ThreadInformationClass", "void *", "Ulong", "Ulong *"),
                nodiscard=True,
            ),
            Symbol(
                "ZwQueryInformationThread",
                "NtStatus",
                ("Handle", "ThreadInformationClass", "void *", "Ulong", "Ulong *"),
                nodiscard=True,
            ),
            Symbol(
                "RtlAdjustPrivilege",
                "NtStatus",
                ("Ulong", "Boolean", "Boolean", "Boolean *"),
                nodiscard=True,
            ),
            Symbol(
                "NtCreateEvent",
                "NtStatus",
                (
                    "Handle *",
                    "Ulong",
                    "ObjectAttributes const *",
                    "EventType",
                    "Boolean",
                ),
                nodiscard=True,
            ),
            Symbol(
                "ZwCreateEvent",
                "NtStatus",
                (
                    "Handle *",
                    "Ulong",
                    "ObjectAttributes const *",
                    "EventType",
                    "Boolean",
                ),
                nodiscard=True,
            ),
            Symbol(
                "NtSetEvent",
                "NtStatus",
                ("Handle", "Long *"),
                nodiscard=True,
            ),
            Symbol(
                "ZwSetEvent",
                "NtStatus",
                ("Handle", "Long *"),
                nodiscard=True,
            ),
            Symbol(
                "NtResetEvent",
                "NtStatus",
                ("Handle", "Long *"),
                nodiscard=True,
            ),
            Symbol(
                "ZwResetEvent",
                "NtStatus",
                ("Handle", "Long *"),
                nodiscard=True,
            ),
            Symbol(
                "NtCreateSemaphore",
                "NtStatus",
                (
                    "Handle *",
                    "AccessMask",
                    "ObjectAttributes const *",
                    "Long",
                    "Long",
                ),
                nodiscard=True,
            ),
            Symbol(
                "ZwCreateSemaphore",
                "NtStatus",
                (
                    "Handle *",
                    "AccessMask",
                    "ObjectAttributes const *",
                    "Long",
                    "Long",
                ),
                nodiscard=True,
            ),
            Symbol(
                "NtOpenSemaphore",
                "NtStatus",
                (
                    "Handle *",
                    "AccessMask",
                    "ObjectAttributes const *",
                ),
                nodiscard=True,
            ),
            Symbol(
                "ZwOpenSemaphore",
                "NtStatus",
                (
                    "Handle *",
                    "AccessMask",
                    "ObjectAttributes const *",
                ),
                nodiscard=True,
            ),
            Symbol(
                "NtReleaseSemaphore",
                "NtStatus",
                ("Handle", "Long", "Long *"),
                nodiscard=True,
            ),
            Symbol(
                "ZwReleaseSemaphore",
                "NtStatus",
                ("Handle", "Long", "Long *"),
                nodiscard=True,
            ),
            Symbol(
                "NtSetInformationObject",
                "NtStatus",
                ("Handle", "ObjectInformationClass", "void *", "Ulong"),
                nodiscard=True,
            ),
            Symbol(
                "ZwSetInformationObject",
                "NtStatus",
                ("Handle", "ObjectInformationClass", "void *", "Ulong"),
                nodiscard=True,
            ),
            Symbol(
                "NtQueryAuxiliaryCounterFrequency",
                "NtStatus",
                ("Ulong64 *",),
                nodiscard=True,
            ),
            Symbol(
                "ZwQueryAuxiliaryCounterFrequency",
                "NtStatus",
                ("Ulong64 *",),
                nodiscard=True,
            ),
            Symbol(
                "RtlDetermineDosPathNameType_U",
                "RtlPathType",
                ("char16_t const *",),
                nodiscard=True,
            ),
            Symbol(
                "RtlGetFullPathName_U",
                "Ulong",
                ("char16_t const *", "Ulong", "char16_t *", "char16_t **"),
                nodiscard=True,
            ),
            Symbol(
                "AlpcInitializeMessageAttribute",
                "NtStatus",
                (
                    "Ulong",
                    "AlpcMessageAttributes *",
                    "::std::size_t",
                    "::std::size_t *",
                ),
                nodiscard=True,
            ),
            Symbol(
                "AlpcGetMessageAttribute",
                "void*",
                ("AlpcMessageAttributes*", "Ulong"),
                nodiscard=True,
            ),
            Symbol(
                "NtAlpcCreatePort",
                "NtStatus",
                ("Handle *", "ObjectAttributes *", "AlpcPortAttributes *"),
                nodiscard=True,
            ),
            Symbol(
                "ZwAlpcCreatePort",
                "NtStatus",
                ("Handle *", "ObjectAttributes *", "AlpcPortAttributes *"),
                nodiscard=True,
            ),
            Symbol(
                "NtAlpcConnectPort",
                "NtStatus",
                (
                    "Handle *",
                    "UnicodeString const *",
                    "ObjectAttributes *",
                    "AlpcPortAttributes *",
                    "Ulong",
                    "void *",
                    "PortMessage *",
                    "::std::size_t *",
                    "AlpcMessageAttributes *",
                    "AlpcMessageAttributes *",
                    "Long64 *",
                ),
                nodiscard=True,
            ),
            Symbol(
                "ZwAlpcConnectPort",
                "NtStatus",
                (
                    "Handle *",
                    "UnicodeString const *",
                    "ObjectAttributes *",
                    "AlpcPortAttributes *",
                    "Ulong",
                    "void *",
                    "PortMessage *",
                    "::std::size_t *",
                    "AlpcMessageAttributes *",
                    "AlpcMessageAttributes *",
                    "Long64 *",
                ),
                nodiscard=True,
            ),
            Symbol(
                "NtAlpcSendWaitReceivePort",
                "NtStatus",
                (
                    "Handle",
                    "Ulong",
                    "PortMessage *",
                    "AlpcMessageAttributes *",
                    "PortMessage *",
                    "::std::size_t *",
                    "AlpcMessageAttributes *",
                    "Long64 *",
                ),
                nodiscard=True,
            ),
            Symbol(
                "ZwAlpcSendWaitReceivePort",
                "NtStatus",
                (
                    "Handle",
                    "Ulong",
                    "PortMessage *",
                    "AlpcMessageAttributes *",
                    "PortMessage *",
                    "::std::size_t *",
                    "AlpcMessageAttributes *",
                    "Long64 *",
                ),
                nodiscard=True,
            ),
            Symbol(
                "NtAlpcAcceptConnectPort",
                "NtStatus",
                (
                    "Handle *",
                    "Handle",
                    "Ulong",
                    "ObjectAttributes *",
                    "AlpcPortAttributes *",
                    "void *",
                    "PortMessage *",
                    "AlpcMessageAttributes *",
                    "Boolean",
                ),
                nodiscard=True,
            ),
            Symbol(
                "ZwAlpcAcceptConnectPort",
                "NtStatus",
                (
                    "Handle *",
                    "Handle",
                    "Ulong",
                    "ObjectAttributes *",
                    "AlpcPortAttributes *",
                    "void *",
                    "PortMessage *",
                    "AlpcMessageAttributes *",
                    "Boolean",
                ),
                nodiscard=True,
            ),
            Symbol(
                "AlpcGetHeaderSize",
                "Ulong",
                ("Ulong",),
                nodiscard=True,
            ),
            Symbol(
                "NtAlpcImpersonateClientOfPort",
                "NtStatus",
                ("Handle", "PortMessage *", "void *"),
                nodiscard=True,
            ),
            Symbol(
                "ZwAlpcImpersonateClientOfPort",
                "NtStatus",
                ("Handle", "PortMessage *", "void *"),
                nodiscard=True,
            ),
            Symbol(
                "NtAlpcImpersonateClientContainerOfPort",
                "NtStatus",
                ("Handle", "PortMessage *", "Ulong"),
                nodiscard=True,
            ),
            Symbol(
                "ZwAlpcImpersonateClientContainerOfPort",
                "NtStatus",
                ("Handle", "PortMessage *", "Ulong"),
                nodiscard=True,
            ),
            Symbol(
                "NtAlpcDisconnectPort",
                "NtStatus",
                ("Handle", "Ulong"),
                nodiscard=True,
            ),
            Symbol(
                "ZwAlpcDisconnectPort",
                "NtStatus",
                ("Handle", "Ulong"),
                nodiscard=True,
            ),
            Symbol(
                "NtAlpcCreatePortSection",
                "NtStatus",
                (
                    "Handle",
                    "Ulong",
                    "Handle",
                    "::std::size_t",
                    "Handle *",
                    "::std::size_t *",
                ),
                nodiscard=True,
            ),
            Symbol(
                "ZwAlpcCreatePortSection",
                "NtStatus",
                (
                    "Handle",
                    "Ulong",
                    "Handle",
                    "::std::size_t",
                    "Handle *",
                    "::std::size_t *",
                ),
                nodiscard=True,
            ),
            Symbol(
                "NtAlpcCreateSectionView",
                "NtStatus",
                ("Handle", "Ulong", "AlpcDataViewAttr *"),
                nodiscard=True,
            ),
            Symbol(
                "ZwAlpcCreateSectionView",
                "NtStatus",
                ("Handle", "Ulong", "AlpcDataViewAttr *"),
                nodiscard=True,
            ),
            Symbol(
                "AlpcMaxAllowedMessageLength",
                "Ulong",
                (),
                nodiscard=True,
            ),
            Symbol(
                "NtAlpcQueryInformationMessage",
                "NtStatus",
                (
                    "Handle",
                    "PortMessage *",
                    "AlpcMessageInformationClass",
                    "void *",
                    "Ulong",
                    "Ulong *",
                ),
                nodiscard=True,
            ),
            Symbol(
                "ZwAlpcQueryInformationMessage",
                "NtStatus",
                (
                    "Handle",
                    "PortMessage *",
                    "AlpcMessageInformationClass",
                    "void *",
                    "Ulong",
                    "Ulong *",
                ),
                nodiscard=True,
            ),
            Symbol(
                "NtAlpcCreateSecurityContext",
                "NtStatus",
                ("Handle", "Ulong", "AlpcSecurityAttr *"),
                nodiscard=True,
            ),
            Symbol(
                "ZwAlpcCreateSecurityContext",
                "NtStatus",
                ("Handle", "Ulong", "AlpcSecurityAttr *"),
                nodiscard=True,
            ),
            Symbol(
                "NtAlpcOpenSenderThread",
                "NtStatus",
                (
                    "Handle *",
                    "Handle",
                    "PortMessage *",
                    "Ulong",
                    "Ulong",
                    "ObjectAttributes *",
                ),
                nodiscard=True,
            ),
            Symbol(
                "ZwAlpcOpenSenderThread",
                "NtStatus",
                (
                    "Handle *",
                    "Handle",
                    "PortMessage *",
                    "Ulong",
                    "Ulong",
                    "ObjectAttributes *",
                ),
                nodiscard=True,
            ),
            Symbol(
                "NtTerminateProcess",
                "NtStatus",
                ("Handle", "Long"),
                nodiscard=True,
            ),
            Symbol(
                "ZwTerminateProcess",
                "NtStatus",
                ("Handle", "Long"),
                nodiscard=True,
            ),
            Symbol(
                "NtDeviceIoControlFile",
                "NtStatus",
                (
                    "Handle",
                    "Handle",
                    "IoApcRoutine",
                    "void *",
                    "IoStatusBlock *",
                    "Ulong",
                    "void *",
                    "Ulong",
                    "void *",
                    "Ulong",
                ),
                nodiscard=True,
            ),
            Symbol(
                "ZwDeviceIoControlFile",
                "NtStatus",
                (
                    "Handle",
                    "Handle",
                    "IoApcRoutine",
                    "void *",
                    "IoStatusBlock *",
                    "Ulong",
                    "void *",
                    "Ulong",
                    "void *",
                    "Ulong",
                ),
                nodiscard=True,
            ),
            Symbol(
                "RtlAcquirePrivilege",
                "NtStatus",
                ("Ulong *", "Ulong", "Ulong", "void **"),
                nodiscard=True,
            ),
            Symbol(
                "RtlReleasePrivilege",
                "void",
                ("void *",),
            ),
            Symbol(
                "RtlQueryEnvironmentVariable_U",
                "NtStatus",
                ("void *", "UnicodeString const *", "UnicodeString *"),
                nodiscard=True,
            ),
            Symbol(
                "NtSetInformationVirtualMemory",
                "NtStatus",
                (
                    "Handle",
                    "VirtualMemoryInformationClass",
                    "::std::size_t",
                    "MemoryRangeEntry *",
                    "void *",
                    "Ulong",
                ),
                nodiscard=True,
            ),
            Symbol(
                "ZwSetInformationVirtualMemory",
                "NtStatus",
                (
                    "Handle",
                    "VirtualMemoryInformationClass",
                    "::std::size_t",
                    "MemoryRangeEntry *",
                    "void *",
                    "Ulong",
                ),
                nodiscard=True,
            ),
            Symbol(
                "NtDelayExecution",
                "NtStatus",
                ("Boolean", "Long64 *"),
                nodiscard=True,
            ),
            Symbol(
                "ZwDelayExecution",
                "NtStatus",
                ("Boolean", "Long64 *"),
                nodiscard=True,
            ),
            Symbol(
                "NtYieldExecution",
                "NtStatus",
                (),
                nodiscard=True,
            ),
            Symbol(
                "ZwYieldExecution",
                "NtStatus",
                (),
                nodiscard=True,
            ),
            Symbol(
                "NtSetTimerResolution",
                "NtStatus",
                ("Ulong", "Boolean", "Ulong *"),
                nodiscard=True,
            ),
            Symbol(
                "ZwSetTimerResolution",
                "NtStatus",
                ("Ulong", "Boolean", "Ulong *"),
                nodiscard=True,
            ),
            Symbol(
                "NtCreateTimer",
                "NtStatus",
                ("Handle *", "Ulong", "ObjectAttributes const *", "TimerType"),
                nodiscard=True,
            ),
            Symbol(
                "ZwCreateTimer",
                "NtStatus",
                ("Handle *", "Ulong", "ObjectAttributes const *", "TimerType"),
                nodiscard=True,
            ),
            Symbol(
                "NtSetTimer",
                "NtStatus",
                (
                    "Handle",
                    "Long64 *",
                    "TimerApcRoutine",
                    "void *",
                    "Boolean",
                    "Long",
                    "Boolean *",
                ),
                nodiscard=True,
            ),
            Symbol(
                "ZwSetTimer",
                "NtStatus",
                (
                    "Handle",
                    "Long64 *",
                    "TimerApcRoutine",
                    "void *",
                    "Boolean",
                    "Long",
                    "Boolean *",
                ),
                nodiscard=True,
            ),
            Symbol(
                "NtCancelTimer",
                "NtStatus",
                ("Handle", "Boolean *"),
                nodiscard=True,
            ),
            Symbol(
                "ZwCancelTimer",
                "NtStatus",
                ("Handle", "Boolean *"),
                nodiscard=True,
            ),
            Symbol(
                "RtlAllocateHeap",
                "void *",
                ("Handle", "Ulong", "::std::size_t"),
                nodiscard=True,
            ),
            Symbol(
                "RtlReAllocateHeap",
                "void *",
                ("Handle", "Ulong", "void *", "::std::size_t"),
                nodiscard=True,
            ),
            Symbol(
                "RtlFreeHeap",
                "Boolean",
                ("Handle", "Ulong", "void *"),
                nodiscard=True,
            ),
            Symbol(
                "RtlGetCurrentPeb",
                "Peb *",
                (),
                nodiscard=True,
            ),
            Symbol(
                "RtlSizeHeap",
                "::std::size_t",
                ("Handle", "Ulong", "void const *"),
                nodiscard=True,
            ),
        ),
    ),
    Library(
        api="win32",
        name="kernel32",
        namespace="pltxt2htm::sys_win32",
        definitions_header="win32/definitions.hh",
        symbols=(
            Symbol(
                "LoadLibraryExW",
                "ModuleHandle",
                ("wchar_t const*", "Handle", "Dword"),
                nodiscard=True,
            ),
            Symbol(
                "GetProcAddress",
                "Procedure",
                ("ModuleHandle", "char const*"),
                nodiscard=True,
            ),
            Symbol(
                "FreeLibrary",
                "Bool",
                ("ModuleHandle",),
                nodiscard=True,
            ),
            Symbol("LoadLibraryA", "ModuleHandle", ("char const*",), nodiscard=True),
            Symbol(
                "LoadLibraryW", "ModuleHandle", ("wchar_t const*",), nodiscard=True
            ),
            Symbol(
                "LoadLibraryExA",
                "ModuleHandle",
                ("char const*", "Handle", "Dword"),
                nodiscard=True,
            ),
            Symbol(
                "CreateFileMappingA",
                "Handle",
                (
                    "Handle",
                    "SecurityAttributes*",
                    "Dword",
                    "Dword",
                    "Dword",
                    "char const*",
                ),
                nodiscard=True,
            ),
            Symbol(
                "CreateFileMappingW",
                "Handle",
                (
                    "Handle",
                    "SecurityAttributes*",
                    "Dword",
                    "Dword",
                    "Dword",
                    "wchar_t const*",
                ),
                nodiscard=True,
            ),
            Symbol(
                "MapViewOfFile",
                "void*",
                ("Handle", "Dword", "Dword", "Dword", "::std::size_t"),
                nodiscard=True,
            ),
            Symbol("GetStdHandle", "Handle", ("Dword",), nodiscard=True),
            Symbol(
                "GetModuleHandleA", "ModuleHandle", ("char const*",), nodiscard=True
            ),
            Symbol(
                "GetModuleHandleW", "ModuleHandle", ("wchar_t const*",), nodiscard=True
            ),
            Symbol("GetLastError", "Dword", (), nodiscard=True),
            Symbol(
                "FormatMessageA",
                "Dword",
                ("Dword", "void const*", "Dword", "Dword", "char*", "Dword", "char**"),
                nodiscard=True,
            ),
            Symbol(
                "FormatMessageW",
                "Dword",
                (
                    "Dword",
                    "void const*",
                    "Dword",
                    "Dword",
                    "wchar_t*",
                    "Dword",
                    "char**",
                ),
                nodiscard=True,
            ),
            Symbol("SetEndOfFile", "Bool", ("Handle",), nodiscard=True),
            Symbol("UnmapViewOfFile", "Bool", ("void const*",), nodiscard=True),
            Symbol(
                "WriteFile",
                "Bool",
                ("Handle", "void const*", "Dword", "Dword*", "Overlapped*"),
                nodiscard=True,
            ),
            Symbol(
                "ReadFile",
                "Bool",
                ("Handle", "void*", "Dword", "Dword*", "Overlapped*"),
                nodiscard=True,
            ),
            Symbol(
                "SetFilePointer",
                "Dword",
                ("Handle", "Long", "Long*", "Dword"),
                nodiscard=True,
            ),
            Symbol(
                "SetFilePointerEx",
                "Bool",
                ("Handle", "Long64", "Long64*", "Dword"),
                nodiscard=True,
            ),
            Symbol(
                "DuplicateHandle",
                "Bool",
                ("Handle", "Handle", "Handle", "Handle*", "Dword", "Bool", "Dword"),
                nodiscard=True,
            ),
            Symbol(
                "CreatePipe",
                "Bool",
                ("Handle*", "Handle*", "SecurityAttributes*", "Dword"),
                nodiscard=True,
            ),
            Symbol("WaitForSingleObject", "Dword", ("Handle", "Dword"), nodiscard=True),
            Symbol(
                "CreateSemaphoreA",
                "Handle",
                ("SecurityAttributes*", "Long", "Long", "char const*"),
                nodiscard=True,
            ),
            Symbol(
                "CreateSemaphoreW",
                "Handle",
                ("SecurityAttributes*", "Long", "Long", "wchar_t const*"),
                nodiscard=True,
            ),
            Symbol("ReleaseSemaphore", "Bool", ("Handle", "Long", "Long*"), nodiscard=True),
            Symbol("CancelIo", "Bool", ("Handle",), nodiscard=True),
            Symbol(
                "GetFileInformationByHandle",
                "Bool",
                ("Handle", "ByHandleFileInformation*"),
                nodiscard=True,
            ),
            Symbol(
                "GetUserDefaultLocaleName", "int", ("wchar_t*", "int"), nodiscard=True
            ),
            Symbol("GetUserDefaultLCID", "Dword", (), nodiscard=True),
            Symbol(
                "GetSystemTimePreciseAsFileTime",
                "void",
                ("FileTime*",),
                nodiscard=False,
            ),
            Symbol("GetSystemTimeAsFileTime", "void", ("FileTime*",), nodiscard=False),
            Symbol("QueryUnbiasedInterruptTime", "Bool", ("Ulong64*",), nodiscard=True),
            Symbol("QueryPerformanceCounter", "Bool", ("Long64*",), nodiscard=True),
            Symbol("QueryPerformanceFrequency", "Bool", ("Long64*",), nodiscard=True),
            Symbol(
                "GetProcessTimes",
                "Bool",
                ("Handle", "FileTime*", "FileTime*", "FileTime*", "FileTime*"),
                nodiscard=True,
            ),
            Symbol(
                "GetThreadTimes",
                "Bool",
                ("Handle", "FileTime*", "FileTime*", "FileTime*", "FileTime*"),
                nodiscard=True,
            ),
            Symbol(
                "GetHandleInformation", "Bool", ("Handle", "Dword*"), nodiscard=True
            ),
            Symbol(
                "SetHandleInformation",
                "Bool",
                ("Handle", "Dword", "Dword"),
                nodiscard=True,
            ),
            Symbol("GetTempPathA", "Dword", ("Dword", "char*"), nodiscard=True),
            Symbol("GetTempPathW", "Dword", ("Dword", "wchar_t*"), nodiscard=True),
            Symbol("CloseHandle", "Bool", ("Handle",), nodiscard=True),
            Symbol(
                "LockFileEx",
                "Bool",
                ("Handle", "Dword", "Dword", "Dword", "Dword", "Overlapped*"),
                nodiscard=True,
            ),
            Symbol(
                "UnlockFileEx",
                "Bool",
                ("Handle", "Dword", "Dword", "Dword", "Overlapped*"),
                nodiscard=True,
            ),
            Symbol(
                "DeviceIoControl",
                "Bool",
                (
                    "Handle",
                    "Dword",
                    "void*",
                    "Dword",
                    "void*",
                    "Dword",
                    "Dword*",
                    "Overlapped*",
                ),
                nodiscard=True,
            ),
            Symbol("GetFileType", "Dword", ("Handle",), nodiscard=True),
            Symbol("GetACP", "Uint", (), nodiscard=True),
            Symbol(
                "GetEnvironmentVariableA",
                "Dword",
                ("char const*", "char*", "Dword"),
                nodiscard=True,
            ),
            Symbol(
                "GetEnvironmentVariableW",
                "Dword",
                ("wchar_t const*", "wchar_t*", "Dword"),
                nodiscard=True,
            ),
            Symbol("GetConsoleMode", "Bool", ("Handle", "Dword*"), nodiscard=True),
            Symbol("SetConsoleMode", "Bool", ("Handle", "Dword"), nodiscard=True),
            Symbol(
                "ReadConsoleA",
                "Bool",
                ("Handle", "void*", "Dword", "Dword*", "void*"),
                nodiscard=True,
            ),
            Symbol(
                "ReadConsoleW",
                "Bool",
                ("Handle", "void*", "Dword", "Dword*", "void*"),
                nodiscard=True,
            ),
            Symbol(
                "WriteConsoleA",
                "Bool",
                ("Handle", "void const*", "Dword", "Dword*", "void*"),
                nodiscard=True,
            ),
            Symbol(
                "WriteConsoleW",
                "Bool",
                ("Handle", "void const*", "Dword", "Dword*", "void*"),
                nodiscard=True,
            ),
            Symbol(
                "GetConsoleScreenBufferInfo",
                "Bool",
                ("Handle", "ConsoleScreenBufferInfo*"),
                nodiscard=True,
            ),
            Symbol(
                "ScrollConsoleScreenBufferA",
                "Bool",
                (
                    "Handle",
                    "SmallRect const*",
                    "SmallRect const*",
                    "Coord",
                    "CharInfo const*",
                ),
                nodiscard=True,
            ),
            Symbol(
                "ScrollConsoleScreenBufferW",
                "Bool",
                (
                    "Handle",
                    "SmallRect const*",
                    "SmallRect const*",
                    "Coord",
                    "CharInfo const*",
                ),
                nodiscard=True,
            ),
            Symbol(
                "SetConsoleCursorPosition", "Bool", ("Handle", "Coord"), nodiscard=True
            ),
            Symbol("InitializeCriticalSection", "void", ("void*",), nodiscard=False),
            Symbol("EnterCriticalSection", "void", ("void*",), nodiscard=False),
            Symbol("TryEnterCriticalSection", "Bool", ("void*",), nodiscard=True),
            Symbol("LeaveCriticalSection", "void", ("void*",), nodiscard=False),
            Symbol("DeleteCriticalSection", "void", ("void*",), nodiscard=False),
            Symbol("GetCurrentProcessId", "Dword", (), nodiscard=True),
            Symbol("FlushFileBuffers", "Bool", ("Handle",), nodiscard=True),
            Symbol(
                "GetQueuedCompletionStatus",
                "Bool",
                ("Handle", "Dword*", "::std::size_t*", "Overlapped**", "Dword"),
                nodiscard=True,
            ),
            Symbol(
                "GetTimeZoneInformation",
                "Dword",
                ("TimeZoneInformation*",),
                nodiscard=True,
            ),
            Symbol("SetConsoleCP", "Bool", ("Uint",), nodiscard=True),
            Symbol("SetConsoleOutputCP", "Bool", ("Uint",), nodiscard=True),
            Symbol("GetConsoleCP", "Uint", (), nodiscard=True),
            Symbol("GetConsoleOutputCP", "Uint", (), nodiscard=True),
            Symbol("GetSystemInfo", "void", ("SystemInfo*",), nodiscard=False),
            Symbol(
                "SetFileInformationByHandle",
                "Bool",
                ("Handle", "FileInfoByHandleClass", "void*", "Dword"),
                nodiscard=True,
            ),
            Symbol(
                "SetFileTime",
                "Bool",
                ("Handle", "FileTime const*", "FileTime const*", "FileTime const*"),
                nodiscard=True,
            ),
            Symbol("AcquireSRWLockExclusive", "void", ("void*",), nodiscard=False),
            Symbol("TryAcquireSRWLockExclusive", "Boolean", ("void*",), nodiscard=True),
            Symbol("ReleaseSRWLockExclusive", "void", ("void*",), nodiscard=False),
            Symbol(
                "CreateProcessW",
                "Bool",
                (
                    "wchar_t const*",
                    "wchar_t*",
                    "SecurityAttributes*",
                    "SecurityAttributes*",
                    "Bool",
                    "Dword",
                    "void*",
                    "wchar_t const*",
                    "StartupInfoW*",
                    "ProcessInformation*",
                ),
                nodiscard=True,
            ),
            Symbol(
                "CreateProcessA",
                "Bool",
                (
                    "char const*",
                    "char*",
                    "SecurityAttributes*",
                    "SecurityAttributes*",
                    "Bool",
                    "Dword",
                    "void*",
                    "char const*",
                    "StartupInfoA*",
                    "ProcessInformation*",
                ),
                nodiscard=True,
            ),
            Symbol(
                "K32GetMappedFileNameW",
                "Dword",
                ("Handle", "void*", "wchar_t*", "Dword"),
                nodiscard=True,
            ),
            Symbol(
                "K32GetMappedFileNameA",
                "Dword",
                ("Handle", "void*", "char*", "Dword"),
                nodiscard=True,
            ),
            Symbol("GetExitCodeProcess", "Bool", ("Handle", "Dword*"), nodiscard=True),
            Symbol(
                "QueryDosDeviceW",
                "Dword",
                ("wchar_t const*", "wchar_t*", "Dword"),
                nodiscard=True,
            ),
            Symbol(
                "QueryDosDeviceA",
                "Dword",
                ("char const*", "char*", "Dword"),
                nodiscard=True,
            ),
            Symbol(
                "FindNextFileW", "Bool", ("Handle", "Win32FindDataW*"), nodiscard=True
            ),
            Symbol(
                "FindNextFileA", "Bool", ("Handle", "Win32FindDataA*"), nodiscard=True
            ),
            Symbol("FindClose", "Bool", ("Handle",), nodiscard=True),
            Symbol("DeleteFileW", "Bool", ("wchar_t const*",), nodiscard=True),
            Symbol("DeleteFileA", "Bool", ("char const*",), nodiscard=True),
            Symbol("RemoveDirectoryW", "Bool", ("wchar_t const*",), nodiscard=True),
            Symbol("RemoveDirectoryA", "Bool", ("char const*",), nodiscard=True),
            Symbol(
                "CreateDirectoryW",
                "Bool",
                ("wchar_t const*", "SecurityAttributes*"),
                nodiscard=True,
            ),
            Symbol(
                "CreateDirectoryA",
                "Bool",
                ("char const*", "SecurityAttributes*"),
                nodiscard=True,
            ),
            Symbol(
                "SetFileAttributesW",
                "Bool",
                ("wchar_t const*", "Dword"),
                nodiscard=True,
            ),
            Symbol(
                "SetFileAttributesA", "Bool", ("char const*", "Dword"), nodiscard=True
            ),
            Symbol("GetFileAttributesW", "Dword", ("wchar_t const*",), nodiscard=True),
            Symbol("GetFileAttributesA", "Dword", ("char const*",), nodiscard=True),
            Symbol(
                "CopyFileW",
                "Bool",
                ("wchar_t const*", "wchar_t const*", "Bool"),
                nodiscard=True,
            ),
            Symbol(
                "CopyFileA",
                "Bool",
                ("char const*", "char const*", "Bool"),
                nodiscard=True,
            ),
            Symbol(
                "MoveFileW",
                "Bool",
                ("wchar_t const*", "wchar_t const*"),
                nodiscard=True,
            ),
            Symbol("MoveFileA", "Bool", ("char const*", "char const*"), nodiscard=True),
            Symbol("TerminateProcess", "Bool", ("Handle", "Uint"), nodiscard=True),
            Symbol(
                "GetFinalPathNameByHandleW",
                "Dword",
                ("Handle", "wchar_t*", "Dword", "Dword"),
                nodiscard=True,
            ),
            Symbol(
                "GetFinalPathNameByHandleA",
                "Dword",
                ("Handle", "char*", "Dword", "Dword"),
                nodiscard=True,
            ),
            Symbol("GetProcessId", "Dword", ("Handle",), nodiscard=True),
            Symbol(
                "ConnectNamedPipe", "Bool", ("Handle", "Overlapped*"), nodiscard=True
            ),
            Symbol("DisconnectNamedPipe", "Bool", ("Handle",), nodiscard=True),
            Symbol(
                "SetWaitableTimer",
                "Bool",
                ("Handle", "Long64 const*", "Long", "TimerApcRoutine", "void*", "Bool"),
                nodiscard=True,
            ),
            Symbol("CancelWaitableTimer", "Bool", ("Handle",), nodiscard=True),
            Symbol(
                "PrefetchVirtualMemory",
                "Bool",
                ("Handle", "::std::size_t", "MemoryRangeEntry*", "Dword"),
                nodiscard=True,
            ),
            Symbol(
                "SetConsoleTextAttribute", "Bool", ("Handle", "Word"), nodiscard=True
            ),
            Symbol("GetCurrentThreadId", "Dword", (), nodiscard=True),
            Symbol("Sleep", "void", ("Dword",), nodiscard=False),
            Symbol("SwitchToThread", "Bool", (), nodiscard=True),
            Symbol("FreeEnvironmentStringsW", "Bool", ("wchar_t*",), nodiscard=True),
            Symbol("FreeEnvironmentStringsA", "Bool", ("char*",), nodiscard=True),
            Symbol(
                "GetFullPathNameW",
                "Dword",
                ("wchar_t const*", "Dword", "wchar_t*", "wchar_t**"),
                nodiscard=True,
            ),
            Symbol(
                "GetFullPathNameA",
                "Dword",
                ("char const*", "Dword", "char*", "char**"),
                nodiscard=True,
            ),
            Symbol(
                "GetVolumeInformationW",
                "Bool",
                (
                    "wchar_t const*",
                    "wchar_t*",
                    "Dword",
                    "Dword*",
                    "Dword*",
                    "Dword*",
                    "wchar_t*",
                    "Dword",
                ),
                nodiscard=True,
            ),
            Symbol(
                "GetVolumeInformationA",
                "Bool",
                (
                    "char const*",
                    "char*",
                    "Dword",
                    "Dword*",
                    "Dword*",
                    "Dword*",
                    "char*",
                    "Dword",
                ),
                nodiscard=True,
            ),
            Symbol(
                "GetDiskFreeSpaceW",
                "Bool",
                ("wchar_t const*", "Dword*", "Dword*", "Dword*", "Dword*"),
                nodiscard=True,
            ),
            Symbol(
                "GetDiskFreeSpaceA",
                "Bool",
                ("char const*", "Dword*", "Dword*", "Dword*", "Dword*"),
                nodiscard=True,
            ),
            Symbol(
                "CreateFileA",
                "Handle",
                (
                    "char const*",
                    "Dword",
                    "Dword",
                    "SecurityAttributes*",
                    "Dword",
                    "Dword",
                    "Handle",
                ),
                nodiscard=True,
            ),
            Symbol(
                "CreateFileW",
                "Handle",
                (
                    "wchar_t const*",
                    "Dword",
                    "Dword",
                    "SecurityAttributes*",
                    "Dword",
                    "Dword",
                    "Handle",
                ),
                nodiscard=True,
            ),
            Symbol(
                "CreateIoCompletionPort",
                "Handle",
                ("Handle", "Handle", "::std::size_t", "Dword"),
                nodiscard=True,
            ),
            Symbol(
                "FindFirstFileA",
                "Handle",
                ("char const*", "Win32FindDataA*"),
                nodiscard=True,
            ),
            Symbol(
                "FindFirstFileW",
                "Handle",
                ("wchar_t const*", "Win32FindDataW*"),
                nodiscard=True,
            ),
            Symbol(
                "CreateNamedPipeA",
                "Handle",
                (
                    "char const*",
                    "Dword",
                    "Dword",
                    "Dword",
                    "Dword",
                    "Dword",
                    "Dword",
                    "SecurityAttributes*",
                ),
                nodiscard=True,
            ),
            Symbol(
                "CreateNamedPipeW",
                "Handle",
                (
                    "wchar_t const*",
                    "Dword",
                    "Dword",
                    "Dword",
                    "Dword",
                    "Dword",
                    "Dword",
                    "SecurityAttributes*",
                ),
                nodiscard=True,
            ),
            Symbol(
                "CreateWaitableTimerA",
                "Handle",
                ("SecurityAttributes*", "Bool", "char const*"),
                nodiscard=True,
            ),
            Symbol(
                "CreateWaitableTimerW",
                "Handle",
                ("SecurityAttributes*", "Bool", "wchar_t const*"),
                nodiscard=True,
            ),
            Symbol(
                "CreateThread",
                "Handle",
                (
                    "SecurityAttributes*",
                    "::std::size_t",
                    "ThreadStartRoutine",
                    "void*",
                    "Dword",
                    "Dword*",
                ),
                nodiscard=True,
            ),
            Symbol("GetEnvironmentStringsA", "char*", (), nodiscard=True),
            Symbol("GetEnvironmentStringsW", "wchar_t*", (), nodiscard=True),
            Symbol("LocalFree", "Handle", ("Handle",), nodiscard=True),
            Symbol(
                "AddVectoredExceptionHandler",
                "Handle",
                ("Dword", "VectoredExceptionHandler"),
                nodiscard=True,
            ),
            Symbol(
                "RaiseException",
                "void",
                ("Dword", "Dword", "Dword", "::std::size_t const*"),
                nodiscard=False,
            ),
            Symbol("ExitProcess", "void", ("Uint",), noreturn=True),
            Symbol(
                "GetProcessHeap",
                "Handle",
                (),
                nodiscard=True,
            ),
            Symbol(
                "HeapAlloc",
                "void*",
                ("Handle", "Dword", "::std::size_t"),
                nodiscard=True,
            ),
            Symbol(
                "HeapReAlloc",
                "void*",
                ("Handle", "Dword", "void*", "::std::size_t"),
                nodiscard=True,
            ),
            Symbol(
                "HeapFree",
                "Bool",
                ("Handle", "Dword", "void*"),
                nodiscard=True,
            ),
            Symbol(
                "HeapSize",
                "::std::size_t",
                ("Handle", "Dword", "void const*"),
                nodiscard=True,
            ),
        ),
    ),
    Library(
        api="win32",
        name="user32",
        namespace="pltxt2htm::sys_win32",
        definitions_header="win32/user32_definitions.hh",
        symbols=(
            Symbol(
                "RegisterClassExW",
                "Word",
                ("WindowClassExW const*",),
                nodiscard=True,
            ),
            Symbol(
                "UnregisterClassW",
                "Bool",
                ("wchar_t const*", "ModuleHandle"),
                nodiscard=True,
            ),
            Symbol(
                "CreateWindowExW",
                "WindowHandle",
                (
                    "Dword",
                    "wchar_t const*",
                    "wchar_t const*",
                    "Dword",
                    "int",
                    "int",
                    "int",
                    "int",
                    "WindowHandle",
                    "MenuHandle",
                    "ModuleHandle",
                    "void*",
                ),
                nodiscard=True,
            ),
            Symbol("DestroyWindow", "Bool", ("WindowHandle",), nodiscard=True),
            Symbol("ShowWindow", "Bool", ("WindowHandle", "int"), nodiscard=True),
            Symbol("UpdateWindow", "Bool", ("WindowHandle",), nodiscard=True),
            Symbol(
                "DefWindowProcW",
                "LongPtr",
                ("WindowHandle", "Uint", "UintPtr", "LongPtr"),
                nodiscard=True,
            ),
            Symbol(
                "GetMessageW",
                "Bool",
                ("Msg*", "WindowHandle", "Uint", "Uint"),
                nodiscard=True,
            ),
            Symbol(
                "PeekMessageW",
                "Bool",
                ("Msg*", "WindowHandle", "Uint", "Uint", "Uint"),
                nodiscard=True,
            ),
            Symbol("TranslateMessage", "Bool", ("Msg const*",), nodiscard=True),
            Symbol("DispatchMessageW", "LongPtr", ("Msg const*",), nodiscard=True),
            Symbol("PostQuitMessage", "void", ("int",), nodiscard=False),
            Symbol(
                "PostMessageW",
                "Bool",
                ("WindowHandle", "Uint", "UintPtr", "LongPtr"),
                nodiscard=True,
            ),
            Symbol("GetClientRect", "Bool", ("WindowHandle", "Rect*"), nodiscard=True),
            Symbol(
                "InvalidateRect",
                "Bool",
                ("WindowHandle", "Rect const*", "Bool"),
                nodiscard=True,
            ),
            Symbol(
                "BeginPaint",
                "DeviceContextHandle",
                ("WindowHandle", "PaintStruct*"),
                nodiscard=True,
            ),
            Symbol("EndPaint", "Bool", ("WindowHandle", "PaintStruct const*"), nodiscard=True),
            Symbol("GetDpiForWindow", "Uint", ("WindowHandle",), nodiscard=True),
            Symbol(
                "AdjustWindowRectExForDpi",
                "Bool",
                ("Rect*", "Dword", "Bool", "Dword", "Uint"),
                nodiscard=True,
            ),
        ),
    ),
    Library(
        api="win32",
        name="d2d1",
        namespace="pltxt2htm::sys_win32",
        definitions_header="win32/d2d1_definitions.hh",
        symbols=(
            Symbol(
                "D2D1CreateFactory",
                "Hresult",
                ("D2d1FactoryType", "Guid const&", "D2d1FactoryOptions const*", "void**"),
                nodiscard=True,
            ),
        ),
    ),
    Library(
        api="win32",
        name="dwrite",
        namespace="pltxt2htm::sys_win32",
        definitions_header="win32/dwrite_definitions.hh",
        symbols=(
            Symbol(
                "DWriteCreateFactory",
                "Hresult",
                ("DwriteFactoryType", "Guid const&", "Unknown**"),
                nodiscard=True,
            ),
        ),
    ),
    Library(
        api="win32",
        name="dbghelp",
        namespace="pltxt2htm::sys_win32",
        definitions_header="win32/dbghelp_definitions.hh",
        symbols=(
            Symbol(
                "SymInitialize",
                "Bool",
                ("Handle", "char const*", "Bool"),
                nodiscard=True,
            ),
            Symbol(
                "SymRefreshModuleList",
                "Bool",
                ("Handle",),
                nodiscard=True,
            ),
            Symbol(
                "SymCleanup",
                "Bool",
                ("Handle",),
                nodiscard=True,
            ),
            Symbol(
                "SymFromAddr",
                "Bool",
                ("Handle", "Dword64", "Dword64*", "SymbolInfo*"),
                nodiscard=True,
            ),
            Symbol(
                "SymGetLineFromAddr64",
                "Bool",
                ("Handle", "Dword64", "Dword*", "ImageHlpLine64*"),
                nodiscard=True,
            ),
            Symbol("SymSetOptions", "Dword", ("Dword",), nodiscard=True),
            Symbol("SymGetOptions", "Dword", (), nodiscard=True),
            Symbol(
                "SymInitializeW",
                "Bool",
                ("Handle", "wchar_t const*", "Bool"),
                nodiscard=True,
            ),
            Symbol(
                "SymGetSearchPath", "Bool", ("Handle", "char*", "Dword"), nodiscard=True
            ),
            Symbol(
                "SymGetSearchPathW",
                "Bool",
                ("Handle", "wchar_t*", "Dword"),
                nodiscard=True,
            ),
            Symbol(
                "SymSetSearchPath", "Bool", ("Handle", "char const*"), nodiscard=True
            ),
            Symbol(
                "SymSetSearchPathW",
                "Bool",
                ("Handle", "wchar_t const*"),
                nodiscard=True,
            ),
            Symbol(
                "SymLoadModuleEx",
                "Dword64",
                (
                    "Handle",
                    "Handle",
                    "char const*",
                    "char const*",
                    "Dword64",
                    "Dword",
                    "ModLoadData*",
                    "Dword",
                ),
                nodiscard=True,
            ),
            Symbol(
                "SymLoadModuleExW",
                "Dword64",
                (
                    "Handle",
                    "Handle",
                    "wchar_t const*",
                    "wchar_t const*",
                    "Dword64",
                    "Dword",
                    "ModLoadData*",
                    "Dword",
                ),
                nodiscard=True,
            ),
            Symbol("SymUnloadModule64", "Bool", ("Handle", "Dword64"), nodiscard=True),
            Symbol(
                "SymGetModuleBase64", "Dword64", ("Handle", "Dword64"), nodiscard=True
            ),
            Symbol(
                "SymGetModuleInfo64",
                "Bool",
                ("Handle", "Dword64", "ImageHlpModule64*"),
                nodiscard=True,
            ),
            Symbol(
                "SymGetModuleInfoW64",
                "Bool",
                ("Handle", "Dword64", "ImageHlpModuleW64*"),
                nodiscard=True,
            ),
            Symbol(
                "SymEnumerateModules64",
                "Bool",
                ("Handle", "SymEnumModulesCallback64", "void*"),
                nodiscard=True,
            ),
            Symbol(
                "SymEnumerateModulesW64",
                "Bool",
                ("Handle", "SymEnumModulesCallbackW64", "void*"),
                nodiscard=True,
            ),
            Symbol(
                "SymFunctionTableAccess64",
                "void*",
                ("Handle", "Dword64"),
                nodiscard=True,
            ),
            Symbol(
                "StackWalk64",
                "Bool",
                (
                    "Dword",
                    "Handle",
                    "Handle",
                    "StackFrame64*",
                    "void*",
                    "ReadProcessMemoryRoutine64",
                    "FunctionTableAccessRoutine64",
                    "GetModuleBaseRoutine64",
                    "TranslateAddressRoutine64",
                ),
                nodiscard=True,
            ),
            Symbol(
                "SymRegisterCallback64",
                "Bool",
                ("Handle", "SymbolRegisteredCallback64", "Ulong64"),
                nodiscard=True,
            ),
            Symbol(
                "SymFromAddrW",
                "Bool",
                ("Handle", "Dword64", "Dword64*", "SymbolInfoW*"),
                nodiscard=True,
            ),
            Symbol(
                "SymFromName",
                "Bool",
                ("Handle", "char const*", "SymbolInfo*"),
                nodiscard=True,
            ),
            Symbol(
                "SymFromNameW",
                "Bool",
                ("Handle", "wchar_t const*", "SymbolInfoW*"),
                nodiscard=True,
            ),
            Symbol(
                "SymFromInlineContext",
                "Bool",
                ("Handle", "Dword64", "Ulong", "Dword64*", "SymbolInfo*"),
                nodiscard=True,
            ),
            Symbol(
                "SymFromInlineContextW",
                "Bool",
                ("Handle", "Dword64", "Ulong", "Dword64*", "SymbolInfoW*"),
                nodiscard=True,
            ),
            Symbol("SymNext", "Bool", ("Handle", "SymbolInfo*"), nodiscard=True),
            Symbol("SymNextW", "Bool", ("Handle", "SymbolInfoW*"), nodiscard=True),
            Symbol("SymPrev", "Bool", ("Handle", "SymbolInfo*"), nodiscard=True),
            Symbol("SymPrevW", "Bool", ("Handle", "SymbolInfoW*"), nodiscard=True),
            Symbol(
                "SymEnumSymbols",
                "Bool",
                ("Handle", "Ulong64", "char const*", "SymEnumSymbolsCallback", "void*"),
                nodiscard=True,
            ),
            Symbol(
                "SymEnumSymbolsW",
                "Bool",
                (
                    "Handle",
                    "Ulong64",
                    "wchar_t const*",
                    "SymEnumSymbolsCallbackW",
                    "void*",
                ),
                nodiscard=True,
            ),
            Symbol(
                "SymEnumSymbolsEx",
                "Bool",
                (
                    "Handle",
                    "Ulong64",
                    "char const*",
                    "SymEnumSymbolsCallback",
                    "void*",
                    "Dword",
                ),
                nodiscard=True,
            ),
            Symbol(
                "SymEnumSymbolsExW",
                "Bool",
                (
                    "Handle",
                    "Ulong64",
                    "wchar_t const*",
                    "SymEnumSymbolsCallbackW",
                    "void*",
                    "Dword",
                ),
                nodiscard=True,
            ),
            Symbol(
                "SymEnumSymbolsForAddr",
                "Bool",
                ("Handle", "Dword64", "SymEnumSymbolsCallback", "void*"),
                nodiscard=True,
            ),
            Symbol(
                "SymEnumSymbolsForAddrW",
                "Bool",
                ("Handle", "Dword64", "SymEnumSymbolsCallbackW", "void*"),
                nodiscard=True,
            ),
            Symbol(
                "SymGetLineFromAddrW64",
                "Bool",
                ("Handle", "Dword64", "Dword*", "ImageHlpLineW64*"),
                nodiscard=True,
            ),
            Symbol(
                "SymGetLineFromInlineContext",
                "Bool",
                ("Handle", "Dword64", "Ulong", "Dword64", "Dword*", "ImageHlpLine64*"),
                nodiscard=True,
            ),
            Symbol(
                "SymGetLineFromInlineContextW",
                "Bool",
                ("Handle", "Dword64", "Ulong", "Dword64", "Dword*", "ImageHlpLineW64*"),
                nodiscard=True,
            ),
            Symbol(
                "SymGetLineFromName64",
                "Bool",
                (
                    "Handle",
                    "char const*",
                    "char const*",
                    "Dword",
                    "Long*",
                    "ImageHlpLine64*",
                ),
                nodiscard=True,
            ),
            Symbol(
                "SymGetLineFromNameW64",
                "Bool",
                (
                    "Handle",
                    "wchar_t const*",
                    "wchar_t const*",
                    "Dword",
                    "Long*",
                    "ImageHlpLineW64*",
                ),
                nodiscard=True,
            ),
            Symbol(
                "SymGetLineNext64",
                "Bool",
                ("Handle", "ImageHlpLine64*"),
                nodiscard=True,
            ),
            Symbol(
                "SymGetLineNextW64",
                "Bool",
                ("Handle", "ImageHlpLineW64*"),
                nodiscard=True,
            ),
            Symbol(
                "SymGetLinePrev64",
                "Bool",
                ("Handle", "ImageHlpLine64*"),
                nodiscard=True,
            ),
            Symbol(
                "SymGetLinePrevW64",
                "Bool",
                ("Handle", "ImageHlpLineW64*"),
                nodiscard=True,
            ),
            Symbol(
                "SymGetTypeFromName",
                "Bool",
                ("Handle", "Ulong64", "char const*", "SymbolInfo*"),
                nodiscard=True,
            ),
            Symbol(
                "SymGetTypeFromNameW",
                "Bool",
                ("Handle", "Ulong64", "wchar_t const*", "SymbolInfoW*"),
                nodiscard=True,
            ),
            Symbol(
                "SymEnumTypesByName",
                "Bool",
                ("Handle", "Ulong64", "char const*", "SymEnumSymbolsCallback", "void*"),
                nodiscard=True,
            ),
            Symbol(
                "SymEnumTypesByNameW",
                "Bool",
                (
                    "Handle",
                    "Ulong64",
                    "wchar_t const*",
                    "SymEnumSymbolsCallbackW",
                    "void*",
                ),
                nodiscard=True,
            ),
            Symbol(
                "SymAddSymbol",
                "Bool",
                ("Handle", "Ulong64", "char const*", "Dword64", "Dword", "Dword"),
                nodiscard=True,
            ),
            Symbol(
                "SymAddSymbolW",
                "Bool",
                ("Handle", "Ulong64", "wchar_t const*", "Dword64", "Dword", "Dword"),
                nodiscard=True,
            ),
            Symbol(
                "SymDeleteSymbol",
                "Bool",
                ("Handle", "Ulong64", "char const*", "Dword64", "Dword"),
                nodiscard=True,
            ),
            Symbol(
                "SymDeleteSymbolW",
                "Bool",
                ("Handle", "Ulong64", "wchar_t const*", "Dword64", "Dword"),
                nodiscard=True,
            ),
            Symbol(
                "SymMatchStringA",
                "Bool",
                ("char const*", "char const*", "Bool"),
                nodiscard=True,
            ),
            Symbol(
                "SymMatchStringW",
                "Bool",
                ("wchar_t const*", "wchar_t const*", "Bool"),
                nodiscard=True,
            ),
            Symbol(
                "UnDecorateSymbolName",
                "Dword",
                ("char const*", "char*", "Dword", "Dword"),
                nodiscard=True,
            ),
            Symbol(
                "UnDecorateSymbolNameW",
                "Dword",
                ("wchar_t const*", "wchar_t*", "Dword", "Dword"),
                nodiscard=True,
            ),
        ),
    ),
)


def validate_libraries() -> None:
    seen: dict[str, str] = {}
    for library in LIBRARIES:
        found: list[str] = []
        for symbol in library.symbols:
            name = symbol.export_name
            owner = seen.get(name)
            if owner is not None:
                if owner == library.name:
                    found.append(name)
                else:
                    raise RuntimeError(
                        f"symbol {name} is declared in both {owner} and {library.name}"
                    )
            seen.setdefault(name, library.name)
        if found:
            raise RuntimeError(
                f"library {library.name} declares duplicate symbols: "
                + ", ".join(found)
            )


MSVC_TARGETS = (
    ("i686", "i686-pc-windows-msvc"),
    ("x64", "x86_64-pc-windows-msvc"),
    ("arm32", "armv7-pc-windows-msvc"),
    ("arm64", "aarch64-pc-windows-msvc"),
    ("arm64ec", "arm64ec-pc-windows-msvc"),
)


GENERATED_NOTICE = "// Generated by scripts/gen_symbols.py. Do not edit.\n"


def format_parameters(parameters: tuple[str, ...]) -> str:
    return ", ".join(parameters)


def declaration(symbol: Symbol, x86_stdcall_stack_bytes: dict[str, int]) -> str:
    attribute = ""
    if symbol.nodiscard:
        attribute += "[[nodiscard]]\n"
    if symbol.noreturn:
        attribute += "[[noreturn]]\n"
    if symbol.calling_convention == "stdcall":
        convention = "PLTXT2HTM_DETAIL_STDCALL"
        suffix = (
            f" PLTXT2HTM_DETAIL_STDCALL_ASM_NAME({symbol.export_name}, "
            f"{x86_stdcall_stack_bytes[symbol.export_name]})"
        )
    elif symbol.calling_convention == "cdecl":
        convention = "PLTXT2HTM_DETAIL_CDECL"
        suffix = f" PLTXT2HTM_DETAIL_CDECL_ASM_NAME({symbol.export_name})"
    else:
        raise ValueError(f"unsupported calling convention: {symbol.calling_convention}")
    return (
        f"{attribute}PLTXT2HTM_DETAIL_DLLIMPORT {symbol.return_type} {convention} {symbol.export_name}"
        f"({format_parameters(symbol.parameters)}) noexcept{suffix};\n"
    )


def generate_declarations(
    library: Library, x86_stdcall_stack_bytes: dict[str, int]
) -> str:
    result = [GENERATED_NOTICE, "// clang-format off\n", "\n"]
    result.extend(
        declaration(symbol, x86_stdcall_stack_bytes) for symbol in library.symbols
    )
    result.append("// clang-format on\n")
    return "".join(result)


def local_probe_source(symbol: Symbol, library: Library) -> str:
    result = symbol.return_type
    parameters = format_parameters(symbol.parameters)
    convention = "__stdcall" if symbol.calling_convention == "stdcall" else "__cdecl"
    return f"""#include "{library.definitions_header}"

namespace {library.namespace} {{
__declspec(dllimport) {result} {convention} {symbol.export_name}({parameters}) noexcept;
}}

auto* volatile pltxt2htm_probe = &::{library.namespace}::{symbol.export_name};
"""


def export_probe_source(symbol: Symbol, library: Library) -> str:
    result = symbol.return_type
    parameters = format_parameters(symbol.parameters)
    convention = "__stdcall" if symbol.calling_convention == "stdcall" else "__cdecl"
    return f"""#include "{library.definitions_header}"

namespace {library.namespace} {{
extern \"C\" __declspec(dllimport) {result} {convention} {symbol.export_name}({parameters}) noexcept;
}}

auto* volatile pltxt2htm_probe = &::{library.namespace}::{symbol.export_name};
"""


def undefined_imports(
    source_text: str,
    label: str,
    target: str,
    clang: str,
    llvm_nm: str,
) -> tuple[str, ...]:
    # The probes only need <cstddef> and <cstdint>, supplied by the repository's
    # freestanding headers. -nostdinc++ and -nostdlibinc keep the compile
    # hermetic: they discard Clang's default C++ headers and the host SDK C
    # headers, so the same probe works for every target even when an MSVC SDK
    # is installed locally.
    compile_command = [
        clang,
        f"--target={target}",
        "-std=c++23",
        "-nostdinc++",
        "-nostdlibinc",
        "-isystem",
        str(PROBE_HEADERS),
    ]
    compile_command.extend(("-I", str(SYS_ROOT), "-x", "c++", "-c", "-o", "-", "-"))
    compile_result = subprocess.run(
        compile_command,
        input=source_text.encode("ascii"),
        check=False,
        capture_output=True,
    )
    if compile_result.returncode != 0:
        raise RuntimeError(
            f"clang failed for {label} ({target}):\n"
            f"{compile_result.stderr.decode(errors='replace').strip()}"
        )
    nm_result = subprocess.run(
        [llvm_nm, "--undefined-only", "--format=posix", "-"],
        input=compile_result.stdout,
        check=False,
        capture_output=True,
    )
    if nm_result.returncode != 0:
        raise RuntimeError(
            f"llvm-nm failed for {label} ({target}):\n"
            f"{nm_result.stderr.decode(errors='replace').strip()}"
        )
    names = [
        line.split()[0]
        for line in nm_result.stdout.decode("ascii").splitlines()
        if line.strip()
    ]
    imported = tuple(name for name in names if "__imp_" in name)
    if not imported:
        raise RuntimeError(
            f"could not identify import symbol for {label} ({target}); found: {names}"
        )
    return imported


def import_flavor(name: str) -> str:
    return "aux" if "__imp_aux_" in name else "native"


def undefined_symbols(
    symbol: Symbol,
    library: Library,
    target: str,
    clang: str,
    llvm_nm: str,
) -> tuple[tuple[str, str], ...]:
    local = undefined_imports(
        local_probe_source(symbol, library),
        symbol.export_name,
        target,
        clang,
        llvm_nm,
    )
    exported = undefined_imports(
        export_probe_source(symbol, library),
        symbol.export_name,
        target,
        clang,
        llvm_nm,
    )
    exported_by_flavor = {import_flavor(name): name for name in exported}
    pairs = tuple((name, exported_by_flavor[import_flavor(name)]) for name in local)
    if len(pairs) != len(exported) or len(exported_by_flavor) != len(exported):
        raise RuntimeError(
            f"could not pair import symbols for {symbol.export_name} ({target}); "
            f"local: {local}; exported: {exported}"
        )
    return pairs


def check_asm_imports(
    library: Library, target: str, expected: set[str], clang: str, llvm_nm: str
) -> None:
    # Compile the actual header in one batch. The MSVC alias probes above do
    # not use the asm labels that Clang sees when consuming the library.
    source = f'#include "{library.api}/{library.name}.hh"\n' + "".join(
        f"auto probe_{symbol.export_name} = &::{library.namespace}::{symbol.export_name};\n"
        for symbol in library.symbols
    )
    actual = set(undefined_imports(source, library.name, target, clang, llvm_nm))
    if actual != expected:
        raise RuntimeError(
            f"import mismatch for {library.name} ({target}): "
            f"missing {sorted(expected - actual)}, unexpected {sorted(actual - expected)}"
        )


def generate_linker_aliases(
    library: Library,
    target: str,
    clang: str,
    llvm_nm: str,
    *,
    check: bool,
) -> tuple[str, dict[str, int]]:
    result = [GENERATED_NOTICE, "// clang-format off\n", "\n"]
    x86_stdcall_stack_bytes: dict[str, int] = {}

    def probe(symbol: Symbol) -> tuple[Symbol, tuple[tuple[str, str], ...]]:
        return symbol, undefined_symbols(symbol, library, target, clang, llvm_nm)

    with concurrent.futures.ThreadPoolExecutor(
        max_workers=min(16, os.cpu_count() or 1)
    ) as executor:
        try:
            paired = list(executor.map(probe, library.symbols))
        except BaseException:
            executor.shutdown(wait=False, cancel_futures=True)
            raise
    if check:
        expected = {exported for _, pairs in paired for _, exported in pairs}
        check_asm_imports(library, target, expected, clang, llvm_nm)
    for symbol, pairs in paired:
        for local, exported in pairs:
            result.append(
                f'#pragma comment(linker, "/alternatename:{local}={exported}")\n'
            )
        if target.startswith("i686-") and symbol.calling_convention == "stdcall":
            match = re.search(r"@(\d+)$", pairs[0][1])
            if match is None:
                raise RuntimeError(
                    f"missing i686 stdcall decoration for {symbol.export_name}: {pairs[0][1]}"
                )
            x86_stdcall_stack_bytes[symbol.export_name] = int(match.group(1))
    result.append("// clang-format on\n")
    return "".join(result), x86_stdcall_stack_bytes


def generated_files(
    clang: str,
    llvm_nm: str,
    library_name: str | None = None,
    *,
    check: bool = False,
) -> dict[pathlib.Path, str]:
    result: dict[pathlib.Path, str] = {}
    for library in LIBRARIES:
        if library_name is not None and library.name != library_name:
            continue
        directory = SYS_ROOT / library.api
        i686_stdcall_stack_bytes: dict[str, int] = {}
        for architecture, target in MSVC_TARGETS:
            aliases, target_stack_bytes = generate_linker_aliases(
                library, target, clang, llvm_nm, check=check
            )
            result[directory / f"{library.name}_msvc_linker_{architecture}.inc"] = (
                aliases
            )
            i686_stdcall_stack_bytes.update(target_stack_bytes)
        result[directory / f"{library.name}.inc"] = generate_declarations(
            library, i686_stdcall_stack_bytes
        )
    return result


def resolve_tool(value: str, description: str) -> str:
    resolved = shutil.which(value)
    if resolved is None:
        raise RuntimeError(f"{description} was not found: {value}")
    return resolved


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument(
        "--check", action="store_true", help="verify generated files and Clang import names"
    )
    parser.add_argument(
        "--library",
        choices=[library.name for library in LIBRARIES],
        help="generate one library",
    )
    parser.add_argument("--clang", default="clang++", help="Clang C++ driver")
    parser.add_argument("--llvm-nm", default="llvm-nm", help="LLVM symbol table dumper")
    arguments = parser.parse_args()

    clang = resolve_tool(arguments.clang, "Clang C++ driver")
    llvm_nm = resolve_tool(arguments.llvm_nm, "llvm-nm")
    if arguments.check:
        validate_libraries()
    files = generated_files(clang, llvm_nm, arguments.library, check=arguments.check)
    stale: list[pathlib.Path] = []
    for path, content in files.items():
        if arguments.check:
            if not path.exists() or path.read_text(encoding="ascii") != content:
                stale.append(path.relative_to(ROOT))
            continue
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(content, encoding="ascii", newline="\n")

    if stale:
        print("Generated symbol files are stale:")
        for path in stale:
            print(f"  {path}")
        return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
