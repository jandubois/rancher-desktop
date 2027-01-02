load '../helpers/load'

local_setup() {
    PROBE_NO_TOP=1
    PROBE_BENCH_UP=1
    PHASE=$(basename "$BATS_TEST_FILENAME" .bats)
}

@test 'create the VM and stop it' {
    rdctl shutdown
    start_container_engine
    wait_for_container_engine
    stop_rd
}

@test 'boot with limactl alone and with RD, in turn' {
    for n in 1 2; do
        timed_boot "$PHASE-lima-$n" start_lima stop_lima
        timed_boot "$PHASE-rd-$n" start_rd stop_rd
    done
}
