#pragma once

#include "common.hpp"
#include <expected>
#include <format>
#include <source_location>
#include <string>
#include <string_view>
#include <utility>

namespace rvm {

enum class ErrorCode : u8 {
  // Filesystem
  FileNotFound,
  FileOpenFailed,
  FileReadFailed,
  FileWriteFailed,
  FileSeekFailed,
  FileSizeFailed,
  FileTooSmall,
  FileTooLarge,
  PermissionDenied,

  // ELF identification
  InvalidElf,
  InvalidElfMagic,
  InvalidElfClass,
  InvalidElfEncoding,
  InvalidElfVersion,
  InvalidElfAbi,
  UnsupportedElfClass,
  UnsupportedElfEncoding,
  UnsupportedElfAbi,
  UnsupportedElfAbiVersion,

  // ELF header
  TruncatedElfHeader,
  InvalidElfHeaderSize,
  InvalidElfType,
  InvalidArchitecture,
  InvalidElfFlags,
  InvalidEntryPoint,
  UnsupportedElfType,
  UnsupportedArchitecture,
  UnsupportedElfVersion,
  UnsupportedElfFlags,

  // ELF program headers
  MissingProgramHeaders,
  InvalidProgramHeaderOffset,
  InvalidProgramHeaderSize,
  InvalidProgramHeaderCount,
  ProgramHeaderTableOutOfBounds,
  TruncatedProgramHeaderTable,
  UnsupportedProgramHeaderType,

  // ELF section headers
  MissingSectionHeaders,
  InvalidSectionHeaderOffset,
  InvalidSectionHeaderSize,
  InvalidSectionHeaderCount,
  InvalidSectionNameIndex,
  SectionHeaderTableOutOfBounds,
  TruncatedSectionHeaderTable,
  InvalidSectionType,
  InvalidSectionOffset,
  InvalidSectionSize,
  InvalidSectionAlignment,
  InvalidSectionLink,
  InvalidSectionInfo,
  InvalidSectionIndex,
  SectionOutOfBounds,

  // ELF loadable segments
  MissingLoadableSegments,
  InvalidSegment,
  InvalidSegmentType,
  InvalidSegmentOffset,
  InvalidSegmentAlignment,
  InvalidSegmentFlags,
  InvalidSegmentFileSize,
  InvalidSegmentMemorySize,
  InvalidSegmentVirtualAddress,
  InvalidSegmentPhysicalAddress,
  SegmentFileSizeExceedsMemorySize,
  SegmentAlignmentMismatch,
  SegmentOutOfBounds,
  SegmentAddressOverflow,
  OverlappingSegments,
  SegmentOutsideGuestMemory,
  SegmentPermissionDenied,
  WritableExecutableSegment,
  SegmentMappingFailed,
  SegmentCopyFailed,
  SegmentZeroFillFailed,

  // ELF entry point
  EntryPointOutOfBounds,
  EntryPointNotMapped,
  EntryPointNotExecutable,
  EntryPointMisaligned,

  // ELF dynamic linking
  InvalidDynamicSection,
  InvalidDynamicEntry,
  MissingDynamicTerminator,
  InvalidInterpreter,
  MissingInterpreter,
  MultipleInterpreters,
  UnsupportedInterpreter,
  UnsupportedDynamicLinking,
  UnsupportedSharedObject,
  UnsupportedTls,

  // ELF symbols and strings
  InvalidSymbolTable,
  InvalidStringTable,
  InvalidSymbolIndex,
  InvalidStringOffset,
  InvalidSymbolBinding,
  InvalidSymbolType,
  UnterminatedString,
  UndefinedSymbol,
  DuplicateSymbol,
  SymbolNotFound,

  // ELF relocations
  InvalidRelocationTable,
  InvalidRelocationOffset,
  InvalidRelocationType,
  InvalidRelocationTarget,
  UnsupportedRelocation,
  RelocationOutOfBounds,
  RelocationOverflow,
  RelocationFailed,

  // Loader
  UnsupportedFormat,
  InvalidImage,
  ImageTooLarge,
  InvalidLoadAddress,
  LoadAddressOverflow,
  AddressSpaceExhausted,
  YouShallNotPass,

  // Memory
  AllocationFailed,
  DeallocationFailed,
  InvalidAddress,
  InvalidMemoryRegion,
  InvalidMemorySize,
  InvalidMemoryAlignment,
  OverlappingMemoryRegion,
  MemoryRegionNotFound,
  MemoryAccessViolation,
  MemoryReadFailed,
  MemoryWriteFailed,
  MemoryMappingFailed,
  MemoryUnmappingFailed,
  MemoryProtectionFailed,
  AddressOverflow,
  UnalignedAccess,
  OutOfBounds,

  // Machine
  InvalidConfiguration,
  InvalidMachineState,
  InvalidCpuState,
  InvalidRegister,
  InvalidInstruction,
  IllegalInstruction,
  UnsupportedInstruction,
  UnsupportedFeature,
  DeviceInitializationFailed,
  DeviceNotFound,
  DeviceAlreadyRegistered,
  InvalidDeviceAddress,
  InvalidInterrupt,
  ExecutionFailed,
  MachineHalted,

  // Internal
  InvalidArgument,
  IntegerOverflow,
  IntegerUnderflow,
  NotImplemented,
  InternalError,
};

[[nodiscard]] constexpr std::string_view to_string(ErrorCode code) noexcept
{
  using enum ErrorCode;

  switch (code) {
  // Filesystem
  case FileNotFound:
    return "File not found";
  case FileOpenFailed:
    return "Failed to open file";
  case FileReadFailed:
    return "Failed to read file";
  case FileWriteFailed:
    return "Failed to write file";
  case FileSeekFailed:
    return "Failed to seek file";
  case FileSizeFailed:
    return "Failed to determine file size";
  case FileTooSmall:
    return "File too small";
  case FileTooLarge:
    return "File too large";
  case PermissionDenied:
    return "Permission denied";

  // ELF identification
  case InvalidElf:
    return "Invalid ELF";
  case InvalidElfMagic:
    return "Invalid ELF magic";
  case InvalidElfClass:
    return "Invalid ELF class";
  case InvalidElfEncoding:
    return "Invalid ELF data encoding";
  case InvalidElfVersion:
    return "Invalid ELF version";
  case InvalidElfAbi:
    return "Invalid ELF OS/ABI";
  case UnsupportedElfClass:
    return "Unsupported ELF class";
  case UnsupportedElfEncoding:
    return "Unsupported ELF endianness";
  case UnsupportedElfAbi:
    return "Unsupported ELF OS/ABI";
  case UnsupportedElfAbiVersion:
    return "Unsupported ELF ABI version";

  // ELF header
  case TruncatedElfHeader:
    return "Truncated ELF header";
  case InvalidElfHeaderSize:
    return "Invalid ELF header size";
  case InvalidElfType:
    return "Invalid ELF object type";
  case InvalidArchitecture:
    return "Invalid architecture";
  case InvalidElfFlags:
    return "Invalid ELF architecture flags";
  case InvalidEntryPoint:
    return "Invalid entry point";
  case UnsupportedElfType:
    return "Unsupported ELF object type";
  case UnsupportedArchitecture:
    return "Unsupported architecture";
  case UnsupportedElfVersion:
    return "Unsupported ELF version";
  case UnsupportedElfFlags:
    return "Unsupported ELF architecture flags";

  // ELF program headers
  case MissingProgramHeaders:
    return "Missing ELF program headers";
  case InvalidProgramHeaderOffset:
    return "Invalid program header table offset";
  case InvalidProgramHeaderSize:
    return "Invalid program header entry size";
  case InvalidProgramHeaderCount:
    return "Invalid program header count";
  case ProgramHeaderTableOutOfBounds:
    return "Program header table exceeds file bounds";
  case TruncatedProgramHeaderTable:
    return "Truncated program header table";
  case UnsupportedProgramHeaderType:
    return "Unsupported program header type";

  // ELF section headers
  case MissingSectionHeaders:
    return "Missing ELF section headers";
  case InvalidSectionHeaderOffset:
    return "Invalid section header table offset";
  case InvalidSectionHeaderSize:
    return "Invalid section header entry size";
  case InvalidSectionHeaderCount:
    return "Invalid section header count";
  case InvalidSectionNameIndex:
    return "Invalid section name string table index";
  case SectionHeaderTableOutOfBounds:
    return "Section header table exceeds file bounds";
  case TruncatedSectionHeaderTable:
    return "Truncated section header table";
  case InvalidSectionType:
    return "Invalid section type";
  case InvalidSectionOffset:
    return "Invalid section offset";
  case InvalidSectionSize:
    return "Invalid section size";
  case InvalidSectionAlignment:
    return "Invalid section alignment";
  case InvalidSectionLink:
    return "Invalid section link";
  case InvalidSectionInfo:
    return "Invalid section information";
  case InvalidSectionIndex:
    return "Invalid section index";
  case SectionOutOfBounds:
    return "Section exceeds file bounds";

  // ELF loadable segments
  case MissingLoadableSegments:
    return "No loadable ELF segments";
  case InvalidSegment:
    return "Invalid ELF segment";
  case InvalidSegmentType:
    return "Invalid segment type";
  case InvalidSegmentOffset:
    return "Invalid segment file offset";
  case InvalidSegmentAlignment:
    return "Invalid segment alignment";
  case InvalidSegmentFlags:
    return "Invalid segment flags";
  case InvalidSegmentFileSize:
    return "Invalid segment file size";
  case InvalidSegmentMemorySize:
    return "Invalid segment memory size";
  case InvalidSegmentVirtualAddress:
    return "Invalid segment virtual address";
  case InvalidSegmentPhysicalAddress:
    return "Invalid segment physical address";
  case SegmentFileSizeExceedsMemorySize:
    return "Segment file size exceeds memory size";
  case SegmentAlignmentMismatch:
    return "Segment virtual address and file offset are incongruent";
  case SegmentOutOfBounds:
    return "Segment exceeds file bounds";
  case SegmentAddressOverflow:
    return "Segment address range overflows";
  case OverlappingSegments:
    return "Overlapping ELF segments";
  case SegmentOutsideGuestMemory:
    return "Segment lies outside guest memory";
  case SegmentPermissionDenied:
    return "Segment permissions rejected";
  case WritableExecutableSegment:
    return "Writable and executable segment rejected";
  case SegmentMappingFailed:
    return "Failed to map segment";
  case SegmentCopyFailed:
    return "Failed to copy segment";
  case SegmentZeroFillFailed:
    return "Failed to zero-fill segment";

  // ELF entry point
  case EntryPointOutOfBounds:
    return "Entry point exceeds address space";
  case EntryPointNotMapped:
    return "Entry point is not mapped";
  case EntryPointNotExecutable:
    return "Entry point is not executable";
  case EntryPointMisaligned:
    return "Entry point is misaligned";

  // ELF dynamic linking
  case InvalidDynamicSection:
    return "Invalid ELF dynamic section";
  case InvalidDynamicEntry:
    return "Invalid dynamic table entry";
  case MissingDynamicTerminator:
    return "Missing DT_NULL terminator";
  case InvalidInterpreter:
    return "Invalid ELF interpreter";
  case MissingInterpreter:
    return "Missing ELF interpreter";
  case MultipleInterpreters:
    return "Multiple PT_INTERP segments";
  case UnsupportedInterpreter:
    return "Unsupported ELF interpreter";
  case UnsupportedDynamicLinking:
    return "Dynamic linking is unsupported";
  case UnsupportedSharedObject:
    return "Shared objects are unsupported";
  case UnsupportedTls:
    return "Thread-local storage is unsupported";

  // ELF symbols and strings
  case InvalidSymbolTable:
    return "Invalid symbol table";
  case InvalidStringTable:
    return "Invalid string table";
  case InvalidSymbolIndex:
    return "Invalid symbol index";
  case InvalidStringOffset:
    return "Invalid string table offset";
  case InvalidSymbolBinding:
    return "Invalid symbol binding";
  case InvalidSymbolType:
    return "Invalid symbol type";
  case UnterminatedString:
    return "Unterminated string";
  case UndefinedSymbol:
    return "Undefined symbol";
  case DuplicateSymbol:
    return "Duplicate symbol";
  case SymbolNotFound:
    return "Symbol not found";

  // ELF relocations
  case InvalidRelocationTable:
    return "Invalid relocation table";
  case InvalidRelocationOffset:
    return "Invalid relocation offset";
  case InvalidRelocationType:
    return "Invalid relocation type";
  case InvalidRelocationTarget:
    return "Invalid relocation target";
  case UnsupportedRelocation:
    return "Unsupported relocation type";
  case RelocationOutOfBounds:
    return "Relocation exceeds mapped memory bounds";
  case RelocationOverflow:
    return "Relocation result overflows target field";
  case RelocationFailed:
    return "Failed to apply relocation";

  // Loader
  case UnsupportedFormat:
    return "Unsupported format";
  case InvalidImage:
    return "Invalid executable image";
  case ImageTooLarge:
    return "Executable image too large";
  case InvalidLoadAddress:
    return "Invalid load address";
  case LoadAddressOverflow:
    return "Load address overflow";
  case AddressSpaceExhausted:
    return "Address space exhausted";
  case YouShallNotPass:
    return "You Shall Not Pass";

  // Memory
  case AllocationFailed:
    return "Memory allocation failed";
  case DeallocationFailed:
    return "Memory deallocation failed";
  case InvalidAddress:
    return "Invalid address";
  case InvalidMemoryRegion:
    return "Invalid memory region";
  case InvalidMemorySize:
    return "Invalid memory size";
  case InvalidMemoryAlignment:
    return "Invalid memory alignment";
  case OverlappingMemoryRegion:
    return "Overlapping memory region";
  case MemoryRegionNotFound:
    return "Memory region not found";
  case MemoryAccessViolation:
    return "Memory access violation";
  case MemoryReadFailed:
    return "Memory read failed";
  case MemoryWriteFailed:
    return "Memory write failed";
  case MemoryMappingFailed:
    return "Memory mapping failed";
  case MemoryUnmappingFailed:
    return "Memory unmapping failed";
  case MemoryProtectionFailed:
    return "Failed to change memory protection";
  case AddressOverflow:
    return "Address overflow";
  case UnalignedAccess:
    return "Unaligned memory access";
  case OutOfBounds:
    return "Out-of-bounds access";

  // Machine
  case InvalidConfiguration:
    return "Invalid configuration";
  case InvalidMachineState:
    return "Invalid machine state";
  case InvalidCpuState:
    return "Invalid CPU state";
  case InvalidRegister:
    return "Invalid register";
  case InvalidInstruction:
    return "Invalid instruction";
  case IllegalInstruction:
    return "Illegal instruction";
  case UnsupportedInstruction:
    return "Unsupported instruction";
  case UnsupportedFeature:
    return "Unsupported feature";
  case DeviceInitializationFailed:
    return "Device initialization failed";
  case DeviceNotFound:
    return "Device not found";
  case DeviceAlreadyRegistered:
    return "Device already registered";
  case InvalidDeviceAddress:
    return "Invalid device address";
  case InvalidInterrupt:
    return "Invalid interrupt";
  case ExecutionFailed:
    return "Execution failed";
  case MachineHalted:
    return "Machine halted";

  // Internal
  case InvalidArgument:
    return "Invalid argument";
  case IntegerOverflow:
    return "Integer overflow";
  case IntegerUnderflow:
    return "Integer underflow";
  case NotImplemented:
    return "Not implemented";
  case InternalError:
    return "Internal error";
  }

  return "Unknown error";
}

struct Error
{
  ErrorCode code;
  std::string message;
  std::source_location location;

  explicit Error(ErrorCode code,
    std::string message = {},
    std::source_location location = std::source_location::current()) noexcept
    : code{ code }, message{ std::move(message) }, location{ location }
  {}
};

template<typename T = void> using Result = std::expected<T, Error>;

[[nodiscard]]
inline std::unexpected<Error> fail(ErrorCode code,
  std::string message = {},
  std::source_location location = std::source_location::current()) noexcept
{ return std::unexpected{ Error{ code, std::move(message), location } }; }

}// namespace rvm

template<> struct std::formatter<rvm::Error>
{
  constexpr auto parse(std::format_parse_context &ctx) { return ctx.begin(); }

  auto format(const rvm::Error &error, std::format_context &ctx) const
  {
    const auto &loc = error.location;

    return std::format_to(ctx.out(),
      "[error] {}{}{}\n"
      "  at {}:{}:{}\n"
      "  in {}",
      rvm::to_string(error.code),
      error.message.empty() ? "" : ": ",
      error.message,
      loc.file_name(),
      loc.line(),
      loc.column(),
      loc.function_name());
  }
};
