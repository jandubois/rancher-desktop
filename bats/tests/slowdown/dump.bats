load '../helpers/load'

local_setup() {
    PROBE_NO_TOP=1
    PROBE_DEEP=1
}

@test 'boot with limactl alone and sample the stacks of the VM process' {
    start_container_engine
    wait_for_container_engine
    stop_everything
    timed_boot early-lima start_lima stop_lima
}
