load '../helpers/load'

@test 'start and stop Rancher Desktop with 4 CPUs' {
    RD_VM_CPUS=4
    repeat_boots rd4 start_rd stop_rd
}
