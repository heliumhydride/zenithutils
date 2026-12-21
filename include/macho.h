#ifndef MACHO_H
#define MACHO_H

#include <stdint.h> // uint32_t

/* references:
       https://en.wikipedia.org/wiki/Mach-O
       https://github.com/apple-oss-distributions/cctools/blob/main/include/mach/machine-cctools.h
       https://github.com/file/file/blob/master/magic/Magdir/mach
*/

typedef struct {
    uint32_t magic;
    uint32_t cpu;
    uint32_t cpu_subtype;
    uint32_t filetype;
    uint32_t load_cmds_num;
    uint32_t load_cmds_size;
    uint32_t flags;
} MachO32_Hdr_t;

typedef struct {
    uint32_t magic;
    uint32_t cpu;
    uint32_t cpu_subtype;
    uint32_t filetype;
    uint32_t load_cmds_num;
    uint32_t load_cmds_size;
    uint32_t flags;
    uint32_t reserved;
} MachO64_Hdr_t;

#define MACHO_MAGIC_32 0xfeedface
#define MACHO_MAGIC_64 0xfeedfacf

#define MACHO_BITNESS_32 0
#define MACHO_BITNESS_64 1

#define MACHO_END_LITTLE 0
#define MACHO_END_BIG    1

#define MACHO_CPU_VAX       0x00000001
#define MACHO_CPU_ROMP      0x00000002
#define MACHO_CPU_NS32032   0x00000004
#define MACHO_CPU_NS32332   0x00000005
#define MACHO_CPU_M68K      0x00000006
#define MACHO_CPU_X86       0x00000007
#define MACHO_CPU_MIPS      0x00000008
#define MACHO_CPU_NS32352   0x00000009
#define MACHO_CPU_PARISC    0x0000000B
#define MACHO_CPU_ARM       0x0000000C
#define MACHO_CPU_M88K      0x0000000D
#define MACHO_CPU_SPARC     0x0000000E
#define MACHO_CPU_I860_BE   0x0000000F
#define MACHO_CPU_ALPHA     0x00000010
#define MACHO_CPU_RS6K      0x00000011
#define MACHO_CPU_POWERPC   0x00000012
#define MACHO_CPU_RISCV     0x00000018

/* from [1]:
The CPU type indicates the instruction set architecture for the code. If the file is for the 64-bit version of the instruction set architecture, the CPU type value has the 0x01000000 bit set. If the file is for the 64-bit version of the instruction set architecture but with 32-bit pointers, the CPU type value has the 0x02000000 bit set. */

#define MACHO_CPU_FLAG_64   0x01000000 
#define MACHO_CPU_FLAG_X32  0x02000000
#define MACHO_CPU_FLAG_ANY  0xFF000000

#define MACHO_SUBTYPE_ARM_ANY        0x00000000
#define MACHO_SUBTYPE_ARM_A500_ARCH  0x00000001 
#define MACHO_SUBTYPE_ARM_A500       0x00000002 
#define MACHO_SUBTYPE_ARM_A440       0x00000003 
#define MACHO_SUBTYPE_ARM_M4         0x00000004 
#define MACHO_SUBTYPE_ARM_V4T        0x00000005 
#define MACHO_SUBTYPE_ARM_V6         0x00000006 
#define MACHO_SUBTYPE_ARM_V5TEJ      0x00000007 
#define MACHO_SUBTYPE_ARM_XSCALE     0x00000008 
#define MACHO_SUBTYPE_ARM_V7         0x00000009 
#define MACHO_SUBTYPE_ARM_V7F        0x0000000A 
#define MACHO_SUBTYPE_ARM_V7S        0x0000000B 
#define MACHO_SUBTYPE_ARM_V7K        0x0000000C 
#define MACHO_SUBTYPE_ARM_V8         0x0000000D 
#define MACHO_SUBTYPE_ARM_V6M        0x0000000E 
#define MACHO_SUBTYPE_ARM_V7M        0x0000000F 
#define MACHO_SUBTYPE_ARM_V7EM       0x00000010 

#define MACHO_SUBTYPE_X86_ANY             0x00000003
#define MACHO_SUBTYPE_X86_486             0x00000004
#define MACHO_SUBTYPE_X86_486SX           0x00000084
#define MACHO_SUBTYPE_X86_586             0x00000005
#define MACHO_SUBTYPE_X86_PENTIUM_M5      0x00000056
#define MACHO_SUBTYPE_PENT                0x00000005
#define MACHO_SUBTYPE_PENTPRO             0x00000016
#define MACHO_SUBTYPE_PENTII_M3           0x00000036
#define MACHO_SUBTYPE_PENTII_M5           0x00000056
#define MACHO_SUBTYPE_PENTIUM_4           0x0000000a
#define MACHO_SUBTYPE_X86_64_H            0x00000008

#define MACHO_TYPE_RELOCATABLE 0x00000001 // Relocatable object file.
#define MACHO_TYPE_PAGED       0x00000002 // Demand paged executable file.
#define MACHO_TYPE_DYLIB_VM    0x00000003 // Fixed VM shared library file.
#define MACHO_TYPE_CORE        0x00000004 // Core file.
#define MACHO_TYPE_PRELOADED   0x00000005 // Preloaded executable file.
#define MACHO_TYPE_DYLIB       0x00000006 // Dynamically bound shared library file.
#define MACHO_TYPE_DYLIB_ED    0x00000007 // Dynamic link editor.
#define MACHO_TYPE_BUNDLE      0x00000008 // Dynamically bound bundle file.
#define MACHO_TYPE_DYLIB_STUB  0x00000009 // Shared library stub for static linking only, no section contents.
#define MACHO_TYPE_DEBUG       0x0000000A // Companion file with only debug sections.
#define MACHO_TYPE_KEXT        0x0000000B // x86_64 kexts.
#define MACHO_TYPE_COMPOSITE   0x0000000C // a file composed of other Mach-Os to be run in the same userspace sharing a single linkedit.

#define MACHO_FLAG_NOUNDEF                       1<<0     // The object file has no undefined references.
#define MACHO_FLAG_INCRLINK                      1<<1     /* The object file is the output of an incremental link against a
                                                             base file and can't be link edited again.                        */
#define MACHO_FLAG_DYLDLINK                      1<<2     // The object file is input for the dynamic linker and can't be statically link edited again.
#define MACHO_FLAG_BINDATLOAD                    1<<3     // The object file's undefined references are bound by the dynamic linker when loaded.
#define MACHO_FLAG_PREBOUND                      1<<4     // The file has its dynamic undefined references prebound.
#define MACHO_FLAG_SPLITSEG                      1<<5     // The file has its read-only and read-write segments split.
#define MACHO_FLAG_LAZYINIT                      1<<6     /* The shared library init routine is to be run lazily via
                                                             catching memory faults to its writeable segments (obsolete). */
#define MACHO_FLAG_TWOLEVEL                      1<<7     // The image is using two-level name space bindings.
#define MACHO_FLAG_FORCE_FLAT                    1<<8     // The executable is forcing all images to use flat name space bindings.
#define MACHO_FLAG_NOMULTIDEFS                   1<<9     /* This umbrella guarantees no multiple definitions of symbols in
                                                             its sub-images so the two-level namespace hints can always be used.   */
#define MACHO_FLAG_NOFIXPREBINDING               1<<10    // Do not have dyld notify the prebinding agent about this executable.
#define MACHO_FLAG_PREBINDABLE                   1<<11    /* The binary is not prebound but can have its prebinding redone.
                                                             only used when MH_PREBOUND is not set.                           */
#define MACHO_FLAG_ALLMODSBOUND                  1<<12    // Indicates that this binary binds to all two-level namespace modules of its dependent libraries.
#define MACHO_FLAG_SUBSECTIONS_VIA_SYMBOLS       1<<13    // Safe to divide up the sections into sub-sections via symbols for dead code stripping.
#define MACHO_FLAG_CANONICAL                     1<<14    // The binary has been canonicalized via the un-prebind operation.
#define MACHO_FLAG_WEAK_DEFINES                  1<<15    // The final linked image contains external weak symbols.
#define MACHO_FLAG_BINDS_TO_WEAK                 1<<16    // The final linked image uses weak symbols.
#define MACHO_FLAG_ALLOW_STACK_EXEC              1<<17    // When this bit is set, all stacks in the task will be given stack execution privilege.
#define MACHO_FLAG_ROOT_SAFE                     1<<18    // When this bit is set, the binary declares it is safe for use in processes with uid zero.
#define MACHO_FLAG_SETUID_SAFE                   1<<19    // When this bit is set, the binary declares it is safe for use in processes when UGID is true.
#define MACHO_FLAG_NO_REEXPORTED_DYLIBS          1<<20    /* When this bit is set on a dylib, the static linker does not need
                                                             to examine dependent dylibs to see if any are re-exported.         */
#define MACHO_FLAG_PIE                           1<<21    // When this bit is set, the OS will load the main executable at a random address.
#define MACHO_FLAG_DEAD_STRIPPABLE_DYLIB         1<<22    /* Only for use on dylibs. When linking against a dylib that has this bit set,
                                                             the static linker will automatically not create a load command to the dylib
                                                             if no symbols are being referenced from the dylib.                            */
#define MACHO_FLAG_HAS_TLV_DESCRIPTORS           1<<23    // Contains a section of type S_THREAD_LOCAL_VARIABLES.
#define MACHO_FLAG_NO_HEAP_EXECUTION             1<<24    /* When this bit is set, the OS will run the main executable with a
                                                             non-executable heap even on platforms (e.g. i386) that don't require it.   */
#define MACHO_FLAG_APP_EXTENSION                 1<<25    // The code was linked for use in an application.
#define MACHO_FLAG_NLIST_OUTOFSYNC_WITH_DYLDINFO 1<<26    /* The external symbols listed in the nlist symbol table do not include
                                                             all the symbols listed in the dyld info.                               */
#define MACHO_FLAG_SIM_SUPPORT                   1<<27    /* Allow LC_MIN_VERSION_MACOS and LC_BUILD_VERSION load commands with
                                                             the platforms macOS, macCatalyst, iOSSimulator, tvOSSimulator and watchOSSimulator. */
#define MACHO_FLAG_DYLIB_IN_CACHE                1<<31    /* Only for use on dylibs. When this bit is set, the dylib is part of
                                                             the dyld shared cache, rather than loose in the filesystem.          */

#endif // MACHO_H
