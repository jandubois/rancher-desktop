load '../helpers/load'

@test 'start and stop the VM with limactl' {
    RD_VM_CPUS=4
    timed_boot create start_rd stop_rd
    repeat_boots lima start_lima stop_lima
}
