load '../helpers/load'

@test 'start and stop Rancher Desktop for 70 minutes' {
    PROBE_BOOTS=40
    PROBE_MINUTES=70
    repeat_boots rdlong start_rd stop_rd
}
