load '../helpers/load'

local_setup() {
    PROBE_NO_TOP=1
    PROBE_DEEP=1
}

@test 'boot with limactl alone once, before the slowdown' {
    if [[ $BATS_TEST_FILENAME != */early.bats ]]; then
        skip "only for the early measurement"
    fi
    start_container_engine
    wait_for_container_engine
    stop_everything
    deep_probe early
    timed_boot early-lima start_lima stop_lima
}

@test 'boot with limactl alone and with RD, in turn, after the slowdown' {
    if [[ $BATS_TEST_FILENAME != */very-late.bats ]]; then
        skip "only for the late measurement"
    fi
    stop_everything
    deep_probe late
    for n in 1 2; do
        timed_boot "late-lima-$n" start_lima stop_lima
        timed_boot "late-rd-$n" start_rd stop_rd
    done
}
