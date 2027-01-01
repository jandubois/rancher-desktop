load '../helpers/load'

@test 'boot twice before the treatment' {
    stop_rd
    host_bench before
    timed_boot before-1 start_rd stop_rd
    timed_boot before-2 start_rd stop_rd
}

@test 'apply the treatment' {
    host_bench treatment-start
    apply_treatment
    host_bench treatment-end
}

@test 'boot twice after the treatment' {
    timed_boot after-1 start_rd stop_rd
    timed_boot after-2 start_rd stop_rd
    host_bench after
}
