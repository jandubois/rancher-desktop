// SPDX-License-Identifier: Apache-2.0
// SPDX-FileCopyrightText: SUSE LLC
// SPDX-FileCopyrightText: The Rancher Desktop Authors

// Scratch code for a CI experiment; not for merging.
//
// Run four loops in a VM without an operating system, and print the median
// time of each on one line.  Intel Macs only.  Build and sign with
//   cc -O1 -arch x86_64 -framework Hypervisor -o tinyvm tinyvm.c
//   codesign --sign - --entitlements tinyvm.entitlements tinyvm

#include <Hypervisor/hv.h>
#include <Hypervisor/hv_arch_vmx.h>
#include <Hypervisor/hv_vmx.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <time.h>

#define ROUNDS 5
#define PAGE 4096UL
#define MEMORY (256UL << 20)
#define CODE 0x1000UL
#define TOUCH_START 0x100000UL
#define TOUCH_PAGES ((MEMORY - TOUCH_START) / PAGE)
#define EXITS 20000
#define SPINS 100000000U

static hv_vcpuid_t vcpu;
static uint8_t *memory;

static double now_ns(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec * 1e9 + ts.tv_nsec;
}

static void check(hv_return_t ret, const char *what) {
    if (ret != HV_SUCCESS) {
        fprintf(stderr, "%s: 0x%x\n", what, (unsigned)ret);
        exit(1);
    }
}

static uint64_t rvmcs(uint32_t field) {
    uint64_t value;
    check(hv_vmx_vcpu_read_vmcs(vcpu, field, &value), "read vmcs");
    return value;
}

static void wvmcs(uint32_t field, uint64_t value) {
    if (hv_vmx_vcpu_write_vmcs(vcpu, field, value) != HV_SUCCESS) {
        fprintf(stderr, "write vmcs field 0x%x\n", field);
        exit(1);
    }
}

// Set the wanted control bits that the CPU allows, and those that it requires.
static void wcontrols(uint32_t field, hv_vmx_capability_t capability, uint64_t wanted) {
    uint64_t cap;
    check(hv_vmx_read_capability(capability, &cap), "read capability");
    wvmcs(field, (wanted | (cap & 0xffffffff)) & (cap >> 32));
}

static void wsegment(uint32_t selector, uint32_t limit, uint32_t ar, uint32_t base,
                     uint64_t limit_value, uint64_t ar_value) {
    wvmcs(selector, 0);
    wvmcs(limit, limit_value);
    wvmcs(ar, ar_value);
    wvmcs(base, 0);
}

static void map_memory(void) {
    memory = mmap(NULL, MEMORY, PROT_READ | PROT_WRITE, MAP_ANON | MAP_PRIVATE, -1, 0);
    if (memory == MAP_FAILED) {
        perror("mmap");
        exit(1);
    }
    check(hv_vm_map(memory, 0, MEMORY, HV_MEMORY_READ | HV_MEMORY_WRITE | HV_MEMORY_EXEC), "hv_vm_map");
}

// Use 32-bit protected mode without paging, so that the guest can reach all
// its memory without page tables of its own.
static void create_vm(void) {
    check(hv_vm_create(HV_VM_DEFAULT), "hv_vm_create");
    map_memory();
    check(hv_vcpu_create(&vcpu, HV_VCPU_DEFAULT), "hv_vcpu_create");
    wcontrols(VMCS_CTRL_PIN_BASED, HV_VMX_CAP_PINBASED, 0);
    wcontrols(VMCS_CTRL_CPU_BASED, HV_VMX_CAP_PROCBASED, CPU_BASED_HLT);
    wcontrols(VMCS_CTRL_CPU_BASED2, HV_VMX_CAP_PROCBASED2, CPU_BASED2_UNRESTRICTED);
    wcontrols(VMCS_CTRL_VMENTRY_CONTROLS, HV_VMX_CAP_ENTRY, 0);
    wvmcs(VMCS_CTRL_EXC_BITMAP, 0xffffffff);
    wvmcs(VMCS_CTRL_CR0_MASK, 0);
    wvmcs(VMCS_CTRL_CR0_SHADOW, 0);
    wvmcs(VMCS_CTRL_CR4_MASK, 0);
    wvmcs(VMCS_CTRL_CR4_SHADOW, 0);
    wsegment(VMCS_GUEST_CS, VMCS_GUEST_CS_LIMIT, VMCS_GUEST_CS_AR, VMCS_GUEST_CS_BASE, 0xffffffff, 0xc09b);
    wsegment(VMCS_GUEST_DS, VMCS_GUEST_DS_LIMIT, VMCS_GUEST_DS_AR, VMCS_GUEST_DS_BASE, 0xffffffff, 0xc093);
    wsegment(VMCS_GUEST_ES, VMCS_GUEST_ES_LIMIT, VMCS_GUEST_ES_AR, VMCS_GUEST_ES_BASE, 0xffffffff, 0xc093);
    wsegment(VMCS_GUEST_SS, VMCS_GUEST_SS_LIMIT, VMCS_GUEST_SS_AR, VMCS_GUEST_SS_BASE, 0xffffffff, 0xc093);
    wsegment(VMCS_GUEST_FS, VMCS_GUEST_FS_LIMIT, VMCS_GUEST_FS_AR, VMCS_GUEST_FS_BASE, 0, 0x10000);
    wsegment(VMCS_GUEST_GS, VMCS_GUEST_GS_LIMIT, VMCS_GUEST_GS_AR, VMCS_GUEST_GS_BASE, 0, 0x10000);
    wsegment(VMCS_GUEST_LDTR, VMCS_GUEST_LDTR_LIMIT, VMCS_GUEST_LDTR_AR, VMCS_GUEST_LDTR_BASE, 0, 0x10000);
    wsegment(VMCS_GUEST_TR, VMCS_GUEST_TR_LIMIT, VMCS_GUEST_TR_AR, VMCS_GUEST_TR_BASE, 0x67, 0x8b);
    wvmcs(VMCS_GUEST_GDTR_LIMIT, 0);
    wvmcs(VMCS_GUEST_GDTR_BASE, 0);
    wvmcs(VMCS_GUEST_IDTR_LIMIT, 0);
    wvmcs(VMCS_GUEST_IDTR_BASE, 0);
    wvmcs(VMCS_GUEST_CR0, 0x21); // PE | NE
    wvmcs(VMCS_GUEST_CR3, 0);
    wvmcs(VMCS_GUEST_CR4, 0x2000); // VMXE
}

static void destroy_vm(void) {
    check(hv_vcpu_destroy(vcpu), "hv_vcpu_destroy");
    check(hv_vm_unmap(0, MEMORY), "hv_vm_unmap");
    check(hv_vm_destroy(), "hv_vm_destroy");
    munmap(memory, MEMORY);
}

// Run code until it halts, or until it has executed cpuid max_exits times.
static double run(const uint8_t *code, size_t size, uint32_t ecx, int max_exits) {
    memcpy(memory + CODE, code, size);
    check(hv_vcpu_write_register(vcpu, HV_X86_RIP, CODE), "rip");
    check(hv_vcpu_write_register(vcpu, HV_X86_RFLAGS, 2), "rflags");
    check(hv_vcpu_write_register(vcpu, HV_X86_RCX, ecx), "rcx");
    check(hv_vcpu_write_register(vcpu, HV_X86_RDI, TOUCH_START), "rdi");
    int exits = 0;
    double start = now_ns();
    for (;;) {
        check(hv_vcpu_run_until(vcpu, HV_DEADLINE_FOREVER), "hv_vcpu_run_until");
        uint64_t reason = rvmcs(VMCS_RO_EXIT_REASON);
        switch (reason) {
        case VMX_REASON_IRQ:
        case VMX_REASON_EPT_VIOLATION:
            break;
        case VMX_REASON_HLT:
            return now_ns() - start;
        case VMX_REASON_CPUID:
            if (++exits == max_exits) {
                return now_ns() - start;
            }
            check(hv_vcpu_write_register(vcpu, HV_X86_RIP, CODE), "rip");
            break;
        default:
            fprintf(stderr, "unexpected exit reason 0x%llx at 0x%llx, instruction error %llu\n", reason,
                    rvmcs(VMCS_GUEST_RIP), rvmcs(VMCS_RO_INSTR_ERROR));
            exit(1);
        }
    }
}

static int compare(const void *a, const void *b) {
    double x = *(const double *)a, y = *(const double *)b;
    return (x > y) - (x < y);
}

int main(void) {
    static const uint8_t cpuid[] = {0x0f, 0xa2};
    static const uint8_t spin[] = {
        0x49,       // dec ecx
        0x75, 0xfd, // jnz to dec
        0xf4,       // hlt
    };
    static const uint8_t touch[] = {
        0x89, 0x0f,                         // mov [edi], ecx
        0x81, 0xc7, 0x00, 0x10, 0x00, 0x00, // add edi, 4096
        0x49,                               // dec ecx
        0x75, 0xf5,                         // jnz to mov
        0xf4,                               // hlt
    };
    static const char *names[] = {"create_ms", "exit_ns", "first_touch_ns", "touch_again_ns", "spin_ms"};
    enum { N = sizeof(names) / sizeof(names[0]) };
    double result[N][ROUNDS];
    for (int r = 0; r < ROUNDS; r++) {
        double start = now_ns();
        create_vm();
        result[0][r] = (now_ns() - start) / 1e6;
        result[1][r] = run(cpuid, sizeof(cpuid), 0, EXITS) / EXITS;
        result[2][r] = run(touch, sizeof(touch), TOUCH_PAGES, 0) / TOUCH_PAGES;
        result[3][r] = run(touch, sizeof(touch), TOUCH_PAGES, 0) / TOUCH_PAGES;
        result[4][r] = run(spin, sizeof(spin), SPINS, 0) / 1e6;
        destroy_vm();
    }
    for (int i = 0; i < N; i++) {
        qsort(result[i], ROUNDS, sizeof(double), compare);
        printf("%s%s=%.1f", i ? " " : "", names[i], result[i][ROUNDS / 2]);
    }
    printf("\n");
    return 0;
}
