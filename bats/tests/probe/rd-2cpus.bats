load '../helpers/load'

@test 'start and stop Rancher Desktop with 2 CPUs' {
    RD_VM_CPUS=2
    repeat_boots rd2 start_rd stop_rd
}
