#include <stdio.h>           // fprintf(), printf(), fopen(), fclose(), fread(), putchar(), puts()
#include <stdlib.h>          // malloc(), free()
#include <string.h>          // strcmp(), memcpy()
#include "../include/util.h" // get_filesize(), print_error(), reverse_end*()
#include "../include/elf.h"  /* Elf32_Ehdr, Elf64_Ehdr, Elf32_Ehdr, Elf64_Phdr,
                                ELF_BITS_32, ELF_BITS_64, ELF_MSB, ELF_LSB,
                                ABI_*, EM_*, ET_REL, ET_EXEC, ET_DYN, ET_CORE   */
#include "../include/pe.h"   /* DosStub_t, PeHeader_t, Pe32OptHeader_t, Pe32PlusOptHeader_t,
                                IMAGE_FILE_*, IMAGE_SUBSYSTEM_*                              */
#include "../include/macho.h" /* MACHO_MAGIC_32, MACHO_MAGIC_64, MACHO_CPU_*,
                                 MACHO_SUBTYPE_ARM_*, MACHO_SUBTYPE_X86_*, MACHO_TYPE_*, 
                                 MachO32_Hdr_t, MachO64_Hdr_t, MACHO_END_*, MACHO_BITNESS_*, MACHO_FLAG_* */
#include "../config.h"       // EXEDUMP_COLOR1, EXEDUMP_COLOR2

enum formats {
    FMT_AUTO,
    FMT_ELF,
    FMT_PE,
    FMT_MACHO,
    FMT_UNKNOWN
};

int valid_elf_magic(uint8_t* buf);
int valid_pe_magic(uint8_t* buf);
int valid_macho_magic(const uint8_t* buf);
void print_elf_info(uint8_t* buf);
void print_pe_info(uint8_t* buf);
void print_macho_info(const uint8_t* buf);

void print_usage(const char* program)
{
    fprintf(stderr, "usage: %s executable [...]\n", program);
}

int main(int argc, char* argv[])
{
    const char* program = argv[0];

    int exefmt = FMT_AUTO;
    if(argc < 2) {
        print_usage(program);
        return 1;
    }

    int multiple_files = 0;
    if(argc > 2) multiple_files = 1;

    putchar('\n');
    while(*++argv) {
        FILE* fp = fopen(*argv, "rb");
        if(fp == NULL) {
            print_error("%s: %s: could not open file", program, *argv);
            return 1;
        }

        // Read entire file into memory
        size_t filesize = (size_t)get_filesize(fp);
        uint8_t* buf = malloc(filesize);
        if(buf == NULL) {
            print_error("%s: malloc() failed", program);
            return 2;
        }
        fread(buf, filesize, 1, fp);
        fclose(fp);

        // Autodetect
        if(valid_elf_magic(buf)) {
            exefmt = FMT_ELF;
        } else if(valid_pe_magic(buf)) {
            exefmt = FMT_PE;
        } else if(valid_macho_magic(buf)) {
            exefmt = FMT_MACHO;
        } else {
            print_error("%s: could not autodetect format for '%s'", program, *argv);
            free(buf);
            return 1;
        }

        if(multiple_files) printf("%s:\n", *argv);

        // Dispatch accordingly
        switch(exefmt) {
            case FMT_ELF:
                print_elf_info(buf);
                break;
            case FMT_PE:
                print_pe_info(buf);
                break;
            case FMT_MACHO:
                print_macho_info(buf);
                break;
        }

        puts(ANSI_NORM);
        free(buf);
    }
    return 0;
}

int valid_elf_magic(uint8_t* buf)
{
    char magic_buf[5];
    memcpy(magic_buf, buf, 4);
    magic_buf[4] = '\0';
    return(!strcmp(ELF_MAGIC, magic_buf));
}

int valid_pe_magic(uint8_t* buf)
{
    DosStub_t* dos_stub = (DosStub_t*)buf;
    if(dos_stub->Magic != 0x5a4d)
        return 0;

    uintptr_t pe_offset = dos_stub->e_lfanew;
    PeHeader_t* pe = (PeHeader_t*)(buf + pe_offset);

    return(pe->Magic == 0x00004550);
}

int valid_macho_magic(const uint8_t *buf)
{
    const MachO32_Hdr_t *hdr32 = (MachO32_Hdr_t*)buf;
    if(hdr32->magic != MACHO_MAGIC_32) {
        const MachO64_Hdr_t *hdr64 = (MachO64_Hdr_t*)buf;
        return (hdr64->magic == MACHO_MAGIC_64);
    }
    return 1;
}

void print_elf_info(uint8_t* buf)
{
    puts(EXEDUMP_COLOR1 "  Format:       "EXEDUMP_COLOR2"ELF");

    Elf64_Ehdr* elf64 = (Elf64_Ehdr*)buf;
    Elf32_Ehdr* elf32 = (Elf32_Ehdr*)buf;

    // For the elf identifiers, we can assume an architecture, as both are the same size in elf32 and elf64
    printf(EXEDUMP_COLOR1"  Bitness:      "EXEDUMP_COLOR2);
    uint8_t bitness = elf32->e_ident[4]; // needed for later
    switch(bitness) {
        case ELF_BITS_32:
            puts("32");
            break;
        case ELF_BITS_64:
            puts("64");
            break;
        default:
          puts("?");
    }

    printf(EXEDUMP_COLOR1"  Machine:      "EXEDUMP_COLOR2);
    uint16_t machine   = elf64->e_machine;
    uint8_t endianness = elf32->e_ident[5]; // also needed for later
    if(bitness == ELF_BITS_32) machine = elf32->e_machine;
    if(endianness == ELF_MSB)  machine = reverse_end16(machine);

    switch(machine) {
        case EM_NONE:
            puts("None");
            break;
        case EM_SPARC:
            puts("Sparc");
            break;
        case EM_386:
            puts("i386");
            break;
        case EM_68K:
            puts("Motorola M68K");
            break;
        case EM_MIPS:
            puts("MIPS");
            break;
        case EM_MIPS_RS3_LE:
            puts("MIPS Little Endian");
            break;
        case EM_PPC:   // fall
        case EM_PPC64:
            puts("PowerPC");
            break;
        case EM_S390:
            puts("IBM S390");
            break;
        case EM_ARM:
            puts("ARM");
            break;
        case EM_SH:
            puts("Hitachi SH4");
            break;
        case EM_SPARCV9:
            puts("Sparc V9");
            break;
        case EM_IA_64:
            puts("Itanium 64");
            break;
        case EM_X86_64:
            puts("x86_64");
            break;
        case EM_AVR:
            puts("AVR");
            break;
        case EM_AARCH64:
            puts("AArch64");
            break;
        case EM_CUDA:
            puts("Nvidia CUDA");
            break;
        case EM_AMDGPU:
            puts("AMD GPU");
            break;
        case EM_RISCV:
            puts("RISC-V");
            break;
        case EM_LOONG:
            puts("Loongarch");
            break;
        default:
            puts("Unknown");
    }

    printf(EXEDUMP_COLOR1"  Endianness:   "EXEDUMP_COLOR2);
    switch(endianness) {
        case ELF_LSB:
            puts("Little (LSB)");
            break;
        case ELF_MSB:
            puts("Big (MSB)");
            break;
        default:
            puts("?");
    }

    printf(EXEDUMP_COLOR1"  OS:           "EXEDUMP_COLOR2);
    switch(elf32->e_ident[7]) {
        case ABI_SYSV:
            puts("SysV");
            break;
        case ABI_HPUX:
            puts("HP-UX");
            break;
        case ABI_NETBSD:
            puts("NetBSD");
            break;
        case ABI_LINUX:
            puts("Linux");
            break;
        case ABI_HURD:
            puts("GNU/Hurd");
            break;
        case ABI_86OPEN:
            puts("86Open");
            break;
        case ABI_SOLARIS:
            puts("Solaris");
            break;
        case ABI_AIX:
            puts("AIX");
            break;
        case ABI_IRIS:
            puts("IRIS");
            break;
        case ABI_FREEBSD:
            puts("FreeBSD");
            break;
        case ABI_TRU64:
            puts("Tru64");
            break;
        case ABI_MODESTO:
            puts("Modesto");
            break;
        case ABI_OPENBSD:
            puts("OpenBSD");
            break;
        case ABI_ARM_AEABI:
            puts("ARM EABI");
            break;
        case ABI_ARM:
            puts("ARM");
            break;
        case ABI_STANDALONE:
            puts("Standalone");
            break;
        default:
            puts("?");
    }

    uint32_t phoff32 = elf32->e_phoff;
    uint64_t phoff64 = elf64->e_phoff;
    if(endianness == ELF_MSB) {
        phoff32 = reverse_end32(phoff32);
        phoff64 = reverse_end64(phoff64);
    }
    Elf32_Phdr* phdr32 = (Elf32_Phdr*)(buf + phoff32);
    Elf64_Phdr* phdr64 = (Elf64_Phdr*)(buf + phoff64);

    uint16_t phnum = elf64->e_phnum;
    if(bitness == ELF_BITS_32) phnum = elf32->e_phnum;
    if(endianness == ELF_MSB)  phnum = reverse_end16(phnum);
    printf(EXEDUMP_COLOR1"  Headers:      "EXEDUMP_COLOR2"%d\n", phnum);

    int is_dyn_and_exec = 0;
    char* interp = NULL;
    for(int i = 0; i < phnum; i++) {
        uint32_t type = phdr64->p_type;
        if(bitness == ELF_BITS_32) type = phdr32->p_type;
        if(endianness == ELF_MSB)  type = reverse_end32(type);

        uint32_t offset32 = phdr32->p_offset;
        uint64_t offset64 = phdr64->p_offset;
        if(endianness == ELF_MSB) {
            if(bitness == ELF_BITS_32)
                offset32 = reverse_end32(offset32);
            else
                offset64 = reverse_end64(offset64);
        }

        if(type == 3) {
            is_dyn_and_exec = 1;
            if(bitness == ELF_BITS_32)
                interp = (char*)(buf + offset32);
            else
                interp = (char*)(buf + offset64);
        }

        uint16_t phentsize = elf64->e_phentsize;
        if(bitness == ELF_BITS_32) phentsize = elf32->e_phentsize;
        if(endianness == ELF_MSB)  phentsize = reverse_end16(phentsize);
        phdr64 = (Elf64_Phdr*)((uint8_t*)phdr64 + phentsize);
        phdr32 = (Elf32_Phdr*)((uint8_t*)phdr32 + phentsize);
    }

    printf(EXEDUMP_COLOR1"  Type:         "EXEDUMP_COLOR2);
    uint16_t type = elf64->e_type;
    if(bitness == ELF_BITS_32) type = elf32->e_type;
    if(endianness == ELF_MSB)  type = reverse_end16(type);

    switch(type) {
        case ET_REL:
            puts("Relocatable");
            break;
        case ET_EXEC:
            puts("Executable");
            break;
        case ET_DYN:
            if(is_dyn_and_exec)
              puts("Dynamic executable");
            else
              puts("Shared library");
            break;
        case ET_CORE:
            puts("Core dump");
            break;
        default:
            puts("Unknown");
    }

    if(is_dyn_and_exec)
        printf(EXEDUMP_COLOR1"  Interpreter:  "EXEDUMP_COLOR2"%s\n", interp);
}

void print_pe_info(uint8_t* buf)
{
    puts(EXEDUMP_COLOR1"  Format:             "EXEDUMP_COLOR2"PE");

    DosStub_t* dos_stub = (DosStub_t*)buf;
    uintptr_t pe_offset = dos_stub->e_lfanew;
    PeHeader_t* pe = (PeHeader_t*)(buf + pe_offset);

    int is_pe_plus = 0;
    Pe32OptHeader_t* pe_opt = (Pe32OptHeader_t*)((uint8_t*)pe + sizeof(PeHeader_t));
    Pe32PlusOptHeader_t* peplus_opt;
    if(pe_opt->Magic == 0x20b) {
        is_pe_plus = 1;
        peplus_opt = (Pe32PlusOptHeader_t*)pe_opt;
    }

    printf(EXEDUMP_COLOR1"  Bitness:            "EXEDUMP_COLOR2);
    if(is_pe_plus) printf("64 (PE32+)\n");
    else           printf("32 (PE32)\n");

    printf(EXEDUMP_COLOR1"  Machine:            "EXEDUMP_COLOR2);
    switch(pe->Machine) {
        case IMAGE_FILE_MACHINE_UNKNOWN:
            puts("N/A");
            break;
        case IMAGE_FILE_MACHINE_ALPHA:
            puts("Alpha 32");
            break;
        case IMAGE_FILE_MACHINE_ALPHA64:
            puts("Alpha 64");
            break;
        case IMAGE_FILE_MACHINE_AM33:
            puts("Matsushita AM33");
            break;
        case IMAGE_FILE_MACHINE_AMD64:
            puts("AMD64");
            break;
        case IMAGE_FILE_MACHINE_ARM:
            puts("ARM");
            break;
        case IMAGE_FILE_MACHINE_ARM64:
            puts("ARM64");
            break;
        case IMAGE_FILE_MACHINE_ARM64EC:
            puts("ARM64 (Emulation Compatible)");
            break;
        case IMAGE_FILE_MACHINE_ARM64X:
            puts("Combined ARM64/ARM64EC");
            break;
        case IMAGE_FILE_MACHINE_ARMNT:
            puts("ARM (Thumb-2)");
            break;
        case IMAGE_FILE_MACHINE_EBC:
            puts("EFI Byte code");
            break;
        case IMAGE_FILE_MACHINE_I386:
            puts("Intel x86");
            break;
        case IMAGE_FILE_MACHINE_IA64:
            puts("Intel Itanium 64");
            break;
        case IMAGE_FILE_MACHINE_M32R:
            puts("Mitsubishi M32R");
            break;
        case IMAGE_FILE_MACHINE_MIPS16:
            puts("MIPS 16");
            break;
        case IMAGE_FILE_MACHINE_MIPSFPU:
            puts("MIPS (w/ FPU)");
            break;
        case IMAGE_FILE_MACHINE_MIPSFPU16:
            puts("MIPS16 (w/ FPU)");
            break;
        case IMAGE_FILE_MACHINE_POWERPC:
            puts("PowerPC");
            break;
        case IMAGE_FILE_MACHINE_POWERPCFP:
            puts("PowerPC (w/ float support)");
            break;
        case IMAGE_FILE_MACHINE_R4000:
            puts("MIPS little endian");
            break;
        case IMAGE_FILE_MACHINE_RISCV32:
            puts("RISC-V 32");
            break;
        case IMAGE_FILE_MACHINE_RISCV64:
            puts("RISC-V 64");
            break;
        case IMAGE_FILE_MACHINE_RISCV128 :
            puts("RISC-V 128");
            break;
        case IMAGE_FILE_MACHINE_SH3:
            puts("Hitachi SH3");
            break;
        case IMAGE_FILE_MACHINE_SH3DSP:
            puts("Hitachi SH3 DSP");
            break;
        case IMAGE_FILE_MACHINE_SH4:
            puts("Hitachi SH4");
            break;
        case IMAGE_FILE_MACHINE_SH5:
            puts("Hitachi SH5");
            break;
        case IMAGE_FILE_MACHINE_THUMB:
            puts("Thumb");
            break;
        case IMAGE_FILE_MACHINE_WCEMIPSV2:
            puts("MIPS little endian WCE v2");
            break;
        default:
            puts("Unknown");
    }

    printf(EXEDUMP_COLOR1"  Number of Sectors:  "EXEDUMP_COLOR2"%d\n", pe->NumberOfSections);

    printf(EXEDUMP_COLOR1"  Characteristics:    "EXEDUMP_COLOR2);
    if(pe->Characteristics & IMAGE_FILE_RELOCS_STRIPPED)
        printf("relocs_stripped ");
    if(pe->Characteristics & IMAGE_FILE_EXECUTABLE_IMAGE)
        printf("executable ");
    if(pe->Characteristics & IMAGE_FILE_LARGE_ADDRESS_AWARE)
        printf("large_address_aware ");
    if(pe->Characteristics & IMAGE_FILE_32BIT_MACHINE)
        printf("32bit ");
    if(pe->Characteristics & IMAGE_FILE_DEBUG_STRIPPED)
        printf("debug_stripped ");
    if(pe->Characteristics & IMAGE_FILE_REMOVABLE_RUN_FROM_SWAP)
        printf("removable_run_from_swap ");
    if(pe->Characteristics & IMAGE_FILE_NET_RUN_FROM_SWAP)
        printf("net_run_from_swap ");
    if(pe->Characteristics & IMAGE_FILE_SYSTEM)
        printf("system ");
    if(pe->Characteristics & IMAGE_FILE_DLL)
        printf("dll ");
    if(pe->Characteristics & IMAGE_FILE_UP_SYSTEM_ONLY)
        printf("uniprocessor_only ");
    putchar('\n');

    printf(EXEDUMP_COLOR1"  Entry at:           "EXEDUMP_COLOR2);
    if(is_pe_plus) printf("0x%x", peplus_opt->AddressOfEntryPoint);
    else           printf("0x%x", pe_opt->AddressOfEntryPoint);
    putchar('\n');

    printf(EXEDUMP_COLOR1"  OS Version:         "EXEDUMP_COLOR2);
    if(is_pe_plus) {
        printf("%d.%d\n",
            peplus_opt->MajorOperatingSystemVersion,
           peplus_opt->MinorOperatingSystemVersion
        ); 
    } else {
        printf("%d.%d\n",
            pe_opt->MajorOperatingSystemVersion,
            pe_opt->MinorOperatingSystemVersion
        );
    }

    printf(EXEDUMP_COLOR1"  Subsystem:          "EXEDUMP_COLOR2);
    uint16_t subsystem;
    if(is_pe_plus) subsystem = peplus_opt->Subsystem;
    else           subsystem = pe_opt->Subsystem;

    switch(subsystem) {
        case IMAGE_SUBSYSTEM_NATIVE:
            puts("NT Native");
            break;
        case IMAGE_SUBSYSTEM_WINDOWS_GUI:
            puts("Win32 GUI");
            break;
        case IMAGE_SUBSYSTEM_WINDOWS_CUI:
            puts("Win32 Console");
            break;
        case IMAGE_SUBSYSTEM_OS2_CUI:
            puts("OS/2 Console");
            break;
        case IMAGE_SUBSYSTEM_POSIX_CUI:
            puts("POSIX Console");
            break;
        case IMAGE_SUBSYSTEM_NATIVE_WINDOWS:
            puts("Windows 9x VXD");
            break;
        case IMAGE_SUBSYSTEM_WINDOWS_CE_GUI:
            puts("Windows CE");
            break;
        case IMAGE_SUBSYSTEM_EFI_APPLICATION:
            puts("EFI Application");
            break;
        case IMAGE_SUBSYSTEM_EFI_BOOT_SERVICE_DRIVER:
            puts("EFI Driver (w/ Boot services)");
            break;
        case IMAGE_SUBSYSTEM_EFI_RUNTIME_DRIVER:
            puts("EFI Driver (w/ Runtime services)");
            break;
        case IMAGE_SUBSYSTEM_EFI_ROM:
            puts("EFI ROM");
            break;
        case IMAGE_SUBSYSTEM_XBOX:
            puts("XBOX");
            break;
        case IMAGE_SUBSYSTEM_WINDOWS_BOOT_APPLICATION:
            puts("Windows boot application");
            break;
        default:
            puts("Unknown");
    }

    printf(EXEDUMP_COLOR1"  Subsystem Version:  "EXEDUMP_COLOR2);
    if(is_pe_plus) {
        printf("%d.%d\n",
            peplus_opt->MajorSubsystemVersion,
            peplus_opt->MinorSubsystemVersion
        );
    } else {
        printf("%d.%d\n",
            pe_opt->MajorSubsystemVersion,
            pe_opt->MinorSubsystemVersion
        );
    }

    printf(EXEDUMP_COLOR1"  Checksum:           "EXEDUMP_COLOR2);
    if(is_pe_plus) printf("0x%08x", peplus_opt->CheckSum);
    else           printf("0x%08x", pe_opt->CheckSum);
    putchar('\n');
}

void print_macho_info(const uint8_t* buf)
{
    // TODO assume macho32 and macho64 are structurally identical
    MachO32_Hdr_t *hdr = (MachO32_Hdr_t*)buf;
    /*
    int bitness = MACHO_BITNESS_32;
    if(hdr->magic == MACHO_MAGIC_64) bitness = MACHO_BITNESS_64;
    */

    printf(EXEDUMP_COLOR1"  Format:             "EXEDUMP_COLOR2"Mach-O\n");
    
    printf(EXEDUMP_COLOR1"  Machine:            "EXEDUMP_COLOR2);
    switch(hdr->cpu & ~MACHO_CPU_FLAG_ANY) {
        case MACHO_CPU_VAX:
            puts("VAX");
            break;
        case MACHO_CPU_ROMP:
            puts("ROMP");
            break;
        case MACHO_CPU_NS32032:
            puts("NS 32032");
            break;
        case MACHO_CPU_NS32332:
            puts("NS 32332");
            break;
        case MACHO_CPU_M68K:
            puts("Motorola 68k");
            break;
        case MACHO_CPU_MIPS:
            puts("MIPS");
            break;
        case MACHO_CPU_NS32352:
            puts("NS 32352");
            break;
        case MACHO_CPU_PARISC:
            puts("HP-PA");
            break;
        case MACHO_CPU_M88K:
            puts("Motorola 88k");
            break;
        case MACHO_CPU_SPARC:
            puts("SPARC");
            break;
        case MACHO_CPU_I860_BE:
            puts("Intel i860");
            break;
        case MACHO_CPU_ALPHA:
            puts("DEC Alpha");
            break;
        case MACHO_CPU_RS6K:
            puts("RS/6000");
            break;
        case MACHO_CPU_POWERPC:
            puts("PowerPC");
            break;
        case MACHO_CPU_RISCV:
            puts("RISC-V");
            break;

        case MACHO_CPU_X86:
            if(hdr->cpu & MACHO_CPU_FLAG_64)       printf("x86_64");
            else if(hdr->cpu & MACHO_CPU_FLAG_X32) printf("x32");
            else                                   printf("x86");
            switch(hdr->cpu_subtype & 0x0FFFFFFF) {
                case MACHO_SUBTYPE_X86_ANY:
                    //puts(", any");
                    break;
                case MACHO_SUBTYPE_X86_486:
                    puts(", i486");
                    break;
                case MACHO_SUBTYPE_X86_486SX:
                    puts(", i486 SX");
                    break;
                case MACHO_SUBTYPE_PENT:
                    puts(", Pentium (i586)");
                    break;
                case MACHO_SUBTYPE_PENTPRO:
                    puts(", Pentium Pro (i686)");
                    break;
                case MACHO_SUBTYPE_PENTII_M3:
                    puts(", Pentium M5");
                    break;
                case MACHO_SUBTYPE_PENTII_M5:
                    puts(", Pentium M5");
                    break;
                case MACHO_SUBTYPE_PENTIUM_4:
                    puts(", Pentium 4");
                    break;
                case MACHO_SUBTYPE_X86_64_H:
                    puts(", Intel Haswell and compatible");
                    break;
                default:
                    puts(", unknown variant");
            }
            break;

        // TODO finish arm and other cpu subtypes
        case MACHO_CPU_ARM:
            if(hdr->cpu & MACHO_CPU_FLAG_64)   puts("ARM64");
            if(hdr->cpu & MACHO_CPU_FLAG_X32)  puts("ARM64 (32 bit pointers)"); // TODO does this exist
            else                               puts("ARM");
            printf(EXEDUMP_COLOR1"  Machine subtype:    "EXEDUMP_COLOR2);
            switch(hdr->cpu_subtype) {
                case MACHO_SUBTYPE_ARM_ANY:
                    puts("Any");
                    break;
                case MACHO_SUBTYPE_ARM_A500_ARCH:
                    puts("ARM-A500 ARCH");
                    break;
                case MACHO_SUBTYPE_ARM_A500:
                    puts("ARM-A500");
                    break;
                case MACHO_SUBTYPE_ARM_A440:
                    puts("ARM-A440");
                    break;
                case MACHO_SUBTYPE_ARM_M4:
                    puts("ARM-M4");
                    break;
                case MACHO_SUBTYPE_ARM_V4T:
                    puts("ARM-V4T");
                    break;
                case MACHO_SUBTYPE_ARM_V6:
                    puts("ARM-V6");
                    break;
                case MACHO_SUBTYPE_ARM_V5TEJ:
                    puts("ARM-V5TEJ");
                    break;
                case MACHO_SUBTYPE_ARM_XSCALE:
                    puts("ARM-XSCALE");
                    break;
                case MACHO_SUBTYPE_ARM_V7:
                    puts("ARM-V7");
                    break;
                case MACHO_SUBTYPE_ARM_V7F:
                    puts("ARM-V7F");
                    break;
                case MACHO_SUBTYPE_ARM_V7S:
                    puts("ARM-V7S");
                    break;
                case MACHO_SUBTYPE_ARM_V7K:
                    puts("ARM-V7K");
                    break;
                case MACHO_SUBTYPE_ARM_V8:
                    puts("ARM-V8");
                    break;
                case MACHO_SUBTYPE_ARM_V6M:
                    puts("ARM-V6M");
                    break;
                case MACHO_SUBTYPE_ARM_V7M:
                    puts("ARM-V7M");
                    break;
                case MACHO_SUBTYPE_ARM_V7EM:
                    puts("ARM-V7EM");
                    break;
                default:
                    puts("unknown");
            }
            break;

        default:
            puts("unknown");
    }
    putchar('\n');

    printf(EXEDUMP_COLOR1"  Type:               "EXEDUMP_COLOR2);
    switch(hdr->filetype) {
        case MACHO_TYPE_RELOCATABLE:
            puts("Object file");
            break;
        case MACHO_TYPE_PAGED:
            puts("Paged executable");
            break;
        case MACHO_TYPE_DYLIB_VM:
            puts("Fixed virtual memory shared library");
            break;
        case MACHO_TYPE_CORE:
            puts("Core dump");
            break;
        case MACHO_TYPE_PRELOADED:
            puts("Preloaded executable");
            break;
        case MACHO_TYPE_DYLIB:
            puts("Dynamically shared library");
            break;
        case MACHO_TYPE_DYLIB_ED:
            puts("Dynamic linker");
            break;
        case MACHO_TYPE_BUNDLE:
            puts("Dynamic bundle");
            break;
        case MACHO_TYPE_DYLIB_STUB:
            puts("Stub dynamic library");
            break;
        case MACHO_TYPE_DEBUG:
            puts("Debug symbols companion");
            break;
        case MACHO_TYPE_KEXT:
            puts("kext");
            break;
        case MACHO_TYPE_COMPOSITE:
            puts("Composite");
            break;
        default:
            puts("unknown");
            break;
    }

    printf(EXEDUMP_COLOR1"  # of load commands: "EXEDUMP_COLOR2"%d\n", hdr->load_cmds_num);
    printf(EXEDUMP_COLOR1"  Load cmds size:     "EXEDUMP_COLOR2"%d\n", hdr->load_cmds_size);

    
    printf(EXEDUMP_COLOR1"  Flags:              "EXEDUMP_COLOR2);
    if(hdr->flags & MACHO_FLAG_NOUNDEF)                        printf("noundef  ");
    if(hdr->flags & MACHO_FLAG_INCRLINK)                       printf("incrlink  ");
    if(hdr->flags & MACHO_FLAG_DYLDLINK)                       printf("dyldlink  ");
    if(hdr->flags & MACHO_FLAG_BINDATLOAD)                     printf("bindatload  ");
    if(hdr->flags & MACHO_FLAG_PREBOUND)                       printf("prebound  ");
    if(hdr->flags & MACHO_FLAG_SPLITSEG)                       printf("splitseg  ");
    if(hdr->flags & MACHO_FLAG_LAZYINIT)                       printf("lazyinit  ");
    if(hdr->flags & MACHO_FLAG_TWOLEVEL)                       printf("twolevel  ");
    if(hdr->flags & MACHO_FLAG_FORCE_FLAT)                     printf("force_flat  ");
    if(hdr->flags & MACHO_FLAG_NOMULTIDEFS)                    printf("nomultidefs  ");
    if(hdr->flags & MACHO_FLAG_NOFIXPREBINDING)                printf("nofixprebinding  ");
    if(hdr->flags & MACHO_FLAG_PREBINDABLE)                    printf("prebindable  ");
    if(hdr->flags & MACHO_FLAG_ALLMODSBOUND)                   printf("allmodsbound  ");
    if(hdr->flags & MACHO_FLAG_SUBSECTIONS_VIA_SYMBOLS)        printf("subsections_via_symbols  ");
    if(hdr->flags & MACHO_FLAG_CANONICAL)                      printf("canonical  ");
    if(hdr->flags & MACHO_FLAG_WEAK_DEFINES)                   printf("weak_defines  ");
    if(hdr->flags & MACHO_FLAG_BINDS_TO_WEAK)                  printf("binds_to_weak  ");
    if(hdr->flags & MACHO_FLAG_ALLOW_STACK_EXEC)               printf("allow_stack_exec  ");
    if(hdr->flags & MACHO_FLAG_ROOT_SAFE)                      printf("root_safe  ");
    if(hdr->flags & MACHO_FLAG_SETUID_SAFE)                    printf("setuid_safe  ");
    if(hdr->flags & MACHO_FLAG_NO_REEXPORTED_DYLIBS)           printf("no_reexported_dylibs  ");
    if(hdr->flags & MACHO_FLAG_PIE)                            printf("pie  ");
    if(hdr->flags & MACHO_FLAG_DEAD_STRIPPABLE_DYLIB)          printf("dead_strippable_dylib  ");
    if(hdr->flags & MACHO_FLAG_HAS_TLV_DESCRIPTORS)            printf("has_tlv_descriptors  ");
    if(hdr->flags & MACHO_FLAG_NO_HEAP_EXECUTION)              printf("no_heap_execution  ");
    if(hdr->flags & MACHO_FLAG_APP_EXTENSION)                  printf("app_extension  ");
    if(hdr->flags & MACHO_FLAG_NLIST_OUTOFSYNC_WITH_DYLDINFO)  printf("nlist_outofsync_with_dyldinfo  ");
    if(hdr->flags & MACHO_FLAG_SIM_SUPPORT)                    printf("sim_support  ");
    if(hdr->flags & MACHO_FLAG_DYLIB_IN_CACHE)                 printf("dylib_in_cache  ");
    putchar('\n');

}
